#include "AudioDsp.h"

#include <algorithm>
#include <atomic>
#include <cmath>

#if defined(_M_X64) || defined(_M_AMD64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1) || defined(__SSE__)
#define TRE_DSP_SSE 1
#else
#define TRE_DSP_SSE 0
#endif

// AVX2 + FMA and AVX-512 kernels for the HRTF convolution, picked at run time from what the CPU and the operating
// system support (the build itself targets SSE2 only, so TRE still runs on any x86 CPU). AVX-512 only in 64-bit builds.
#if TRE_DSP_SSE
#define TRE_DSP_AVX2 1
#if defined(_M_X64) || defined(_M_AMD64) || defined(__x86_64__)
#define TRE_DSP_AVX512 1
#else
#define TRE_DSP_AVX512 0
#endif
#include <immintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
// MSVC compiles any intrinsic in any function
#define TRE_TARGET_AVX2
#define TRE_TARGET_AVX512
#else
#include <cpuid.h>
// GCC and Clang need the instruction set enabled per function
#define TRE_TARGET_AVX2 __attribute__((target("avx2,fma")))
#define TRE_TARGET_AVX512 __attribute__((target("avx512f,avx2,fma")))
#endif
#else
#define TRE_DSP_AVX2 0
#define TRE_DSP_AVX512 0
#endif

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

    const float kAgcAttack = timeCoefficient(0.003f);
    const float kAgcRelease = timeCoefficient(0.400f);
    // Gain comes down within a couple of milliseconds (no overshoot on the first syllable after a pause) and recovers
    // slowly, so it does not follow the syllables (that would flatten the rhythm of speech and hurt intelligibility).
    const float kAgcGainDown = timeCoefficient(0.0015f);
    const float kAgcGainUp = timeCoefficient(0.250f);
    const float kAgcVoiceRelease = timeCoefficient(0.030f);
    const float kAgcHangRelease = timeCoefficient(3.0f);
    constexpr float kAgcSpeaking = 0.2f; // speaking: at most 14 dB under the level of the last seconds
    // Words stand out of the microphone's own noise by 10 dB; while they do, an older, far higher level fades faster
    const float kAgcFloorRise = timeCoefficient(1.0f);
    const float kAgcWordsRelease = timeCoefficient(0.200f);
    constexpr float kAgcOverFloor = 3.0f;
    constexpr float kAgcTarget = 0.25f;
    constexpr float kAgcGate = 0.004f;
    constexpr float kAgcMinGain = 0.25f;
    constexpr float kAgcMaxGain = 6.0f;


    constexpr int kSmoothBlock = 32;
    const float kCutoffSmooth = 1.0f - std::exp(-static_cast<float>(kSmoothBlock) / (0.05f * kSampleRate));

    // Glides a cutoff frequency towards its target in equal steps on a log scale (one step per smoothing block).
    // Snaps to the target once within 0.1 % (inaudible), so a steady cutoff stays bit-identical and the filter
    // design below it can be skipped instead of being recomputed every block.
    inline float glideCutoff(const float current, const float target) {
        if (current == target) {
            return target;
        }
        const float next = current * std::pow(target / current, kCutoffSmooth);
        return std::fabs(next - target) <= target * 1e-3f ? target : next;
    }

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

float Biquad::magnitude(const float frequency) const {
    const float w = 2.0f * kPi * frequency / kSampleRate;
    const float c1 = std::cos(w), s1 = std::sin(w), c2 = std::cos(2.0f * w), s2 = std::sin(2.0f * w);
    const float numRe = m_b0 + m_b1 * c1 + m_b2 * c2;
    const float numIm = -(m_b1 * s1 + m_b2 * s2);
    const float denRe = 1.0f + m_a1 * c1 + m_a2 * c2;
    const float denIm = -(m_a1 * s1 + m_a2 * s2);
    return std::sqrt((numRe * numRe + numIm * numIm) / std::max(1e-20f, denRe * denRe + denIm * denIm));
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
    m_voiceFast = 0.0f;
    m_voicePeak = 0.0f;
    m_voiceFloor = 0.0f;
}

float Agc::process(const float x) {
    return apply(x, std::fabs(x), true);
}

float Agc::process(const float x, const float voice) {
    const float level = std::fabs(voice);
    m_voiceFast += (level - m_voiceFast) * (level > m_voiceFast ? kAgcAttack : kAgcVoiceRelease);
    m_voiceFloor += (m_voiceFast - m_voiceFloor) * (m_voiceFast < m_voiceFloor ? kAgcVoiceRelease : kAgcFloorRise);
    // A cough or a bump of the microphone is far louder than quiet speech: if its peak faded as slowly as in a pause,
    // the speech after it would pass for a pause and stay turned down for many seconds
    const bool words = m_voiceFast > std::max(kAgcGate, kAgcOverFloor * m_voiceFloor);
    const float release = words ? kAgcWordsRelease : kAgcHangRelease;
    m_voicePeak += (m_voiceFast - m_voicePeak) * (m_voiceFast > m_voicePeak ? kAgcAttack : release);
    return apply(x, level, m_voiceFast > kAgcSpeaking * m_voicePeak);
}

// raise: the gain may go up now
float Agc::apply(const float x, const float level, const bool raise) {
    m_envelope += (level - m_envelope) * (level > m_envelope ? kAgcAttack : kAgcRelease);
    if (m_envelope > kAgcGate) {
        const float desired = std::min(kAgcMaxGain, std::max(kAgcMinGain, kAgcTarget / m_envelope));
        if (raise || desired < m_gain) {
            m_gain += (desired - m_gain) * (desired < m_gain ? kAgcGainDown : kAgcGainUp);
        }
    }
    return x * m_gain;
}

float softClip(const float x) {
    const float magnitude = std::fabs(x);
    if (magnitude <= 0.5f) {
        return x;
    }
    const float limited = 0.5f + 0.5f * fastTanh((magnitude - 0.5f) / 0.5f);
    return x < 0.0f ? -limited : limited;
}

float safetyClip(const float x) {
    const float magnitude = std::fabs(x);
    if (magnitude <= 0.9f) {
        return x;
    }
    const float limited = 0.9f + 0.1f * fastTanh((magnitude - 0.9f) / 0.1f);
    return x < 0.0f ? -limited : limited;
}

// ---------------------------------------------------------------------------------------- Occlusion

float occlusionCutoff(const float occlusion) {
    // 1 -> 18 kHz (open), 0.5 -> about 2.1 kHz (one wall), 0 -> 250 Hz (heavily blocked)
    return 250.0f * std::pow(72.0f, clamp01(occlusion));
}

void OcclusionFilter::reset() {
    m_lowPass.reset();
    m_cutoff = 20000.0f;
    m_designedCutoff = -1.0f;
    m_active = false;
}

void OcclusionFilter::process(float *samples, const int count, const float occlusion) {
    const DenormalGuard denormals; // see AudioDsp.h: no denormal slowdown in fading filters
    const float target = occlusionCutoff(occlusion);
    for (int start = 0; start < count; start += kSmoothBlock) {
        m_cutoff = glideCutoff(m_cutoff, target);
        const bool bypass = (m_cutoff >= 16000.0f) && (target >= 16000.0f);
        if (m_cutoff != m_designedCutoff) {
            m_lowPass.lowPass(std::min(m_cutoff, 20000.0f), 0.6f);
            m_designedCutoff = m_cutoff;
        }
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

// -------------------------------------------------------------------------------------------- Cabin

namespace {
    constexpr int kCabinReflection1 = 110; // 2.3 ms: about 0.8 m, windscreen / roof
    constexpr int kCabinReflection2 = 197; // 4.1 ms: about 1.4 m, the far side of the cabin
    constexpr float kCabinBypass = 0.005f;
}

float cabinCutoff(const float amount) {
    // 0 -> 9 kHz, 0.5 (car) -> about 3.3 kHz, 0.6 (tank) -> about 2.7 kHz, 1 -> 1.2 kHz
    return 9000.0f * std::pow(1200.0f / 9000.0f, clamp01(amount));
}

void CabinFilter::reset() {
    m_lowPass1.reset();
    m_lowPass2.reset();
    m_boxy.reset();
    m_ring.reset();
    m_delay.fill(0.0f);
    m_writePos = 0;
    m_amount = 0.0f;
    design(0.0f);
}

void CabinFilter::design(const float amount) {
    m_designed = amount;
    const float cutoff = cabinCutoff(amount);
    m_lowPass1.lowPass(cutoff, kButterworthQ1);
    m_lowPass2.lowPass(cutoff, kButterworthQ2);
    m_boxy.peak(380.0f, 1.1f, 5.0f * amount);  // small enclosed space: boxy low mids
    m_ring.peak(1300.0f, 6.0f, 4.0f * amount); // panel / glass resonance (where the reflections add up, not cancel)
    m_reflection1 = 0.30f * amount;
    m_reflection2 = -0.20f * amount;            // opposite phase: the far wall is a different path, not a louder copy
    m_trim = std::pow(10.0f, -2.5f * amount / 20.0f); // the boosts must not make the voice louder than before
}

void CabinFilter::process(float *samples, const int count, const float amount) {
    const DenormalGuard denormals; // see AudioDsp.h: no denormal slowdown in fading filters
    const float target = clamp01(amount);
    for (int start = 0; start < count; start += kSmoothBlock) {
        m_amount += (target - m_amount) * kCutoffSmooth;
        const bool bypass = m_amount < kCabinBypass && target < kCabinBypass;
        if (std::fabs(m_amount - m_designed) > 1e-4f) {
            design(m_amount);
        }
        // Blend in over the first tenth, so a door closing (0 -> 0.5) does not switch the filters in abruptly
        const float wet = clamp01(m_amount * 10.0f);
        const int end = std::min(count, start + kSmoothBlock);
        for (int i = start; i < end; ++i) {
            const float x = samples[i];
            m_delay[static_cast<size_t>(m_writePos)] = x;
            const float early = m_delay[static_cast<size_t>((m_writePos - kCabinReflection1) & (kDelaySize - 1))] * m_reflection1
                + m_delay[static_cast<size_t>((m_writePos - kCabinReflection2) & (kDelaySize - 1))] * m_reflection2;
            m_writePos = (m_writePos + 1) & (kDelaySize - 1);
            // Keep the filter state running even when bypassed, so switching in does not click
            float y = m_lowPass2.process(m_lowPass1.process(x + early));
            y = m_ring.process(m_boxy.process(y)) * m_trim;
            if (!bypass) {
                samples[i] = x + (y - x) * wet;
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
    m_writePos = 0;
    m_cutoff = 20000.0f;
    m_designedCutoff = -1.0f;
}

void SpatialPost::process(short *samples, const int frames, const int channels, const float cutoff, const float lateral) {
    const DenormalGuard denormals; // see AudioDsp.h: no denormal slowdown in fading filters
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

    for (int start = 0; start < frames; start += kSmoothBlock) {
        m_cutoff = glideCutoff(m_cutoff, targetCutoff);
        const bool bypass = m_cutoff >= 15500.0f && targetCutoff >= 15500.0f;
        if (m_cutoff != m_designedCutoff) {
            // Set on every channel slot (not only the current count), so a change of channel count finds them up to date
            for (auto &filter : m_lowPass) {
                filter.setCutoff(m_cutoff);
            }
            m_designedCutoff = m_cutoff;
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
                const float out = bypass ? delayed : filtered;
                samples[index] = toShort(std::min(1.0f, std::max(-1.0f, out)) * 32767.0f);
            }
            m_writePos = (m_writePos + 1) % kDelayLength;
        }
    }
}

// ------------------------------------------------------------------------------------- HRTF lookup

namespace {
    constexpr float kRadToDeg = 180.0f / kPi;

    // The 4 grid points around a direction (left ear table) and their bilinear weights.
    struct GridBlend {
        int index[4];
        float weight[4];
    };

    GridBlend gridBlend(const HeadVector &direction) {
        using namespace hrtf;
        // Table azimuth: counter-clockwise from the front seen from above (90 = left). Head x points right.
        float azimuth = std::atan2(-direction.x, direction.z) * kRadToDeg;
        if (azimuth < 0.0f) {
            azimuth += 360.0f;
        }
        const float elevation = std::asin(std::min(1.0f, std::max(-1.0f, direction.y))) * kRadToDeg;

        float fa = std::fmod(azimuth / static_cast<float>(kAzimuthDegrees), static_cast<float>(kAzimuthSteps));
        if (!(fa >= 0.0f)) {
            fa = 0.0f;
        }
        int a0 = static_cast<int>(fa);
        const float ta = fa - static_cast<float>(a0);
        a0 %= kAzimuthSteps;
        const int a1 = (a0 + 1) % kAzimuthSteps;

        float fe = (elevation + 90.0f) / static_cast<float>(kElevationDegrees);
        fe = std::min(static_cast<float>(kElevationSteps - 1), std::max(0.0f, fe));
        int e0 = std::min(kElevationSteps - 2, static_cast<int>(fe));
        const float te = fe - static_cast<float>(e0);
        const int e1 = e0 + 1;

        GridBlend blend;
        blend.index[0] = e0 * kAzimuthSteps + a0;
        blend.index[1] = e0 * kAzimuthSteps + a1;
        blend.index[2] = e1 * kAzimuthSteps + a0;
        blend.index[3] = e1 * kAzimuthSteps + a1;
        blend.weight[0] = (1.0f - te) * (1.0f - ta);
        blend.weight[1] = (1.0f - te) * ta;
        blend.weight[2] = te * (1.0f - ta);
        blend.weight[3] = te * ta;
        return blend;
    }

    inline float dotHead(const HeadVector &a, const HeadVector &b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    inline bool normalizeHead(HeadVector &v) {
        const float length = std::sqrt(dotHead(v, v));
        if (!(length > 1e-4f) || !std::isfinite(length)) {
            return false;
        }
        v.x /= length;
        v.y /= length;
        v.z /= length;
        return true;
    }

    // Turns `from` towards `to` by the given fraction of the angle between them, along the shortest arc.
    // Exactly opposite directions turn through the side, like turning the head.
    HeadVector rotateTowards(const HeadVector &from, const HeadVector &to, const float fraction) {
        const float cosine = std::min(1.0f, std::max(-1.0f, dotHead(from, to)));
        if (cosine > 0.999999f) {
            return to;
        }
        HeadVector perpendicular{ to.x - from.x * cosine, to.y - from.y * cosine, to.z - from.z * cosine };
        if (!normalizeHead(perpendicular)) {
            perpendicular = HeadVector{ from.z, 0.0f, -from.x };
            if (!normalizeHead(perpendicular)) {
                perpendicular = HeadVector{ 1.0f, 0.0f, 0.0f };
            }
        }
        const float step = std::acos(cosine) * fraction;
        HeadVector result{ from.x * std::cos(step) + perpendicular.x * std::sin(step),
            from.y * std::cos(step) + perpendicular.y * std::sin(step),
            from.z * std::cos(step) + perpendicular.z * std::sin(step) };
        return normalizeHead(result) ? result : to;
    }

    constexpr float kEarOffset = 0.0875f;   // ear distance from the head centre (m)
    constexpr float kHrtfDistance = 1.2f;   // distance of the SADIE II measurements (m)
    constexpr float kMinDistance = 0.15f;
    const float kDirectionSmooth = timeCoefficient(0.025f, kSampleRate / static_cast<float>(Binaural::kBlock));
    const float kGainSmooth = timeCoefficient(0.020f, kSampleRate / static_cast<float>(Binaural::kBlock));
    constexpr float kDelayGlide = 0.02f;    // samples per sample
    constexpr float kSilentGain = 1e-5f;    // -100 dB: a gain gliding below this is silence
    constexpr float kDelaySettled = 1e-5f;  // samples: an interaural delay this close to its target has arrived
    const float kFilterChange = std::cos(0.2f / kRadToDeg);

    // ---- HRTF convolution kernels (most of the CPU time)
    // Each computes, for j in [0, count): out[j] = dot(taps, line + j) over kTaps samples. With `previous`, the output
    // crossfades from the previous filter to the new one across the block: old + (new - old) * (j + 1) / count.
    // Unaligned loads throughout: heap objects are only 8-byte aligned on 32-bit Windows.
    static_assert(hrtf::kTaps % 32 == 0, "the convolution kernels need a multiple of 32 taps");

    inline float crossfade(const float old, const float current, const int j, const int count) {
        return old + (current - old) * (static_cast<float>(j + 1) / static_cast<float>(count));
    }

    inline float dotScalar(const float *a, const float *b) {
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        for (int i = 0; i < hrtf::kTaps; i += 4) {
            s0 += a[i] * b[i];
            s1 += a[i + 1] * b[i + 1];
            s2 += a[i + 2] * b[i + 2];
            s3 += a[i + 3] * b[i + 3];
        }
        return (s0 + s1) + (s2 + s3);
    }

    void convolveScalar(const float *taps, const float *previous, const float *line, float *out, const int count) {
        for (int j = 0; j < count; ++j) {
            const float y = dotScalar(taps, line + j);
            out[j] = previous ? crossfade(dotScalar(previous, line + j), y, j, count) : y;
        }
    }

#if TRE_DSP_SSE
    inline float sum128(__m128 v) {
        v = _mm_add_ps(v, _mm_movehl_ps(v, v));
        v = _mm_add_ss(v, _mm_shuffle_ps(v, v, 1));
        return _mm_cvtss_f32(v);
    }

    inline float dotSse(const float *a, const float *b) {
        __m128 s0 = _mm_setzero_ps();
        __m128 s1 = _mm_setzero_ps();
        for (int i = 0; i < hrtf::kTaps; i += 8) {
            s0 = _mm_add_ps(s0, _mm_mul_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i)));
            s1 = _mm_add_ps(s1, _mm_mul_ps(_mm_loadu_ps(a + i + 4), _mm_loadu_ps(b + i + 4)));
        }
        return sum128(_mm_add_ps(s0, s1));
    }

    void convolveSse(const float *taps, const float *previous, const float *line, float *out, const int count) {
        for (int j = 0; j < count; ++j) {
            const float y = dotSse(taps, line + j);
            out[j] = previous ? crossfade(dotSse(previous, line + j), y, j, count) : y;
        }
    }
#endif

#if TRE_DSP_AVX2
    TRE_TARGET_AVX2 inline float sum256(const __m256 v) {
        __m128 s = _mm_add_ps(_mm256_castps256_ps128(v), _mm256_extractf128_ps(v, 1));
        s = _mm_add_ps(s, _mm_movehl_ps(s, s));
        s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1));
        return _mm_cvtss_f32(s);
    }

    TRE_TARGET_AVX2 void convolveAvx2(const float *taps, const float *previous, const float *line, float *out, const int count) {
        if (previous == nullptr) {
            for (int j = 0; j < count; ++j) {
                const float *window = line + j;
                __m256 s0 = _mm256_setzero_ps();
                __m256 s1 = _mm256_setzero_ps();
                for (int i = 0; i < hrtf::kTaps; i += 16) {
                    s0 = _mm256_fmadd_ps(_mm256_loadu_ps(taps + i), _mm256_loadu_ps(window + i), s0);
                    s1 = _mm256_fmadd_ps(_mm256_loadu_ps(taps + i + 8), _mm256_loadu_ps(window + i + 8), s1);
                }
                out[j] = sum256(_mm256_add_ps(s0, s1));
            }
        } else {
            // Both filters in one pass: each window sample is loaded once for the two of them
            for (int j = 0; j < count; ++j) {
                const float *window = line + j;
                __m256 s0 = _mm256_setzero_ps(), s1 = _mm256_setzero_ps();
                __m256 p0 = _mm256_setzero_ps(), p1 = _mm256_setzero_ps();
                for (int i = 0; i < hrtf::kTaps; i += 16) {
                    const __m256 x0 = _mm256_loadu_ps(window + i);
                    const __m256 x1 = _mm256_loadu_ps(window + i + 8);
                    s0 = _mm256_fmadd_ps(_mm256_loadu_ps(taps + i), x0, s0);
                    s1 = _mm256_fmadd_ps(_mm256_loadu_ps(taps + i + 8), x1, s1);
                    p0 = _mm256_fmadd_ps(_mm256_loadu_ps(previous + i), x0, p0);
                    p1 = _mm256_fmadd_ps(_mm256_loadu_ps(previous + i + 8), x1, p1);
                }
                out[j] = crossfade(sum256(_mm256_add_ps(p0, p1)), sum256(_mm256_add_ps(s0, s1)), j, count);
            }
        }
        _mm256_zeroupper(); // no AVX-SSE transition penalty in the SSE2 code that follows
    }
#endif

#if TRE_DSP_AVX512
    TRE_TARGET_AVX512 void convolveAvx512(const float *taps, const float *previous, const float *line, float *out, const int count) {
        if (previous == nullptr) {
            for (int j = 0; j < count; ++j) {
                const float *window = line + j;
                __m512 s0 = _mm512_setzero_ps();
                __m512 s1 = _mm512_setzero_ps();
                for (int i = 0; i < hrtf::kTaps; i += 32) {
                    s0 = _mm512_fmadd_ps(_mm512_loadu_ps(taps + i), _mm512_loadu_ps(window + i), s0);
                    s1 = _mm512_fmadd_ps(_mm512_loadu_ps(taps + i + 16), _mm512_loadu_ps(window + i + 16), s1);
                }
                out[j] = _mm512_reduce_add_ps(_mm512_add_ps(s0, s1));
            }
        } else {
            for (int j = 0; j < count; ++j) {
                const float *window = line + j;
                __m512 s0 = _mm512_setzero_ps(), s1 = _mm512_setzero_ps();
                __m512 p0 = _mm512_setzero_ps(), p1 = _mm512_setzero_ps();
                for (int i = 0; i < hrtf::kTaps; i += 32) {
                    const __m512 x0 = _mm512_loadu_ps(window + i);
                    const __m512 x1 = _mm512_loadu_ps(window + i + 16);
                    s0 = _mm512_fmadd_ps(_mm512_loadu_ps(taps + i), x0, s0);
                    s1 = _mm512_fmadd_ps(_mm512_loadu_ps(taps + i + 16), x1, s1);
                    p0 = _mm512_fmadd_ps(_mm512_loadu_ps(previous + i), x0, p0);
                    p1 = _mm512_fmadd_ps(_mm512_loadu_ps(previous + i + 16), x1, p1);
                }
                out[j] = crossfade(_mm512_reduce_add_ps(_mm512_add_ps(p0, p1)), _mm512_reduce_add_ps(_mm512_add_ps(s0, s1)), j, count);
            }
        }
        _mm256_zeroupper();
    }
#endif

    // ---- CPU feature detection
#if TRE_DSP_SSE
    void cpuid(const unsigned leaf, const unsigned subleaf, unsigned (&registers)[4]) {
#if defined(_MSC_VER) && !defined(__clang__)
        int values[4];
        __cpuidex(values, static_cast<int>(leaf), static_cast<int>(subleaf));
        for (int i = 0; i < 4; ++i) {
            registers[i] = static_cast<unsigned>(values[i]);
        }
#else
        if (!__get_cpuid_count(leaf, subleaf, &registers[0], &registers[1], &registers[2], &registers[3])) {
            registers[0] = registers[1] = registers[2] = registers[3] = 0u;
        }
#endif
    }

    // Register state the operating system saves on a context switch (XCR0). Only valid when OSXSAVE is set.
    uint64_t enabledRegisterState() {
#if defined(_MSC_VER) && !defined(__clang__)
        return static_cast<uint64_t>(_xgetbv(0));
#else
        uint32_t low = 0, high = 0;
        __asm__ volatile("xgetbv" : "=a"(low), "=d"(high) : "c"(0));
        return (static_cast<uint64_t>(high) << 32) | low;
#endif
    }
#endif

    SimdLevel detectSimdLevel() {
#if TRE_DSP_SSE
        unsigned r[4];
        cpuid(0, 0, r);
        const unsigned maxLeaf = r[0];
        cpuid(1, 0, r);
        const bool fma = (r[2] & (1u << 12)) != 0;
        const bool osxsave = (r[2] & (1u << 27)) != 0;
        const bool avx = (r[2] & (1u << 28)) != 0;
        if (maxLeaf < 7 || !fma || !osxsave || !avx) {
            return SimdLevel::sse;
        }
        const uint64_t state = enabledRegisterState();
        if ((state & 0x6u) != 0x6u) { // XMM and YMM state
            return SimdLevel::sse;
        }
        cpuid(7, 0, r);
        if ((r[1] & (1u << 5)) == 0) { // AVX2
            return SimdLevel::sse;
        }
#if TRE_DSP_AVX512
        // AVX-512F, with the opmask and both halves of the ZMM registers saved by the OS
        if ((r[1] & (1u << 16)) != 0 && (state & 0xE6u) == 0xE6u) {
            return SimdLevel::avx512;
        }
#endif
        return SimdLevel::avx2;
#else
        return SimdLevel::scalar;
#endif
    }

    struct SimdState {
        SimdState() : detected(detectSimdLevel()), active(static_cast<int>(detected)) {}
        const SimdLevel detected;
        std::atomic<int> active;
    };

    SimdState &simdState() {
        static SimdState state; // detected once, thread-safe
        return state;
    }

    void convolve(const float *taps, const float *previous, const float *line, float *out, const int count) {
        switch (static_cast<SimdLevel>(simdState().active.load(std::memory_order_relaxed))) {
#if TRE_DSP_AVX512
            case SimdLevel::avx512:
                convolveAvx512(taps, previous, line, out, count);
                return;
#endif
#if TRE_DSP_AVX2
            case SimdLevel::avx2:
                convolveAvx2(taps, previous, line, out, count);
                return;
#endif
#if TRE_DSP_SSE
            case SimdLevel::sse:
                convolveSse(taps, previous, line, out, count);
                return;
#endif
            default:
                convolveScalar(taps, previous, line, out, count);
                return;
        }
    }
}

// ---- Dot product of any length (the radio codecs' resamplers: 40, 120 and 240 taps)
namespace {
    float dotAnyScalar(const float *a, const float *b, const int count) {
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        int i = 0;
        for (; i + 4 <= count; i += 4) {
            s0 += a[i] * b[i];
            s1 += a[i + 1] * b[i + 1];
            s2 += a[i + 2] * b[i + 2];
            s3 += a[i + 3] * b[i + 3];
        }
        for (; i < count; ++i) {
            s0 += a[i] * b[i];
        }
        return (s0 + s1) + (s2 + s3);
    }

#if TRE_DSP_SSE
    float dotAnySse(const float *a, const float *b, const int count) {
        __m128 s0 = _mm_setzero_ps();
        __m128 s1 = _mm_setzero_ps();
        int i = 0;
        for (; i + 8 <= count; i += 8) {
            s0 = _mm_add_ps(s0, _mm_mul_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i)));
            s1 = _mm_add_ps(s1, _mm_mul_ps(_mm_loadu_ps(a + i + 4), _mm_loadu_ps(b + i + 4)));
        }
        if (i + 4 <= count) {
            s0 = _mm_add_ps(s0, _mm_mul_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i)));
            i += 4;
        }
        float sum = sum128(_mm_add_ps(s0, s1));
        for (; i < count; ++i) {
            sum += a[i] * b[i];
        }
        return sum;
    }
#endif

#if TRE_DSP_AVX2
    TRE_TARGET_AVX2 float dotAnyAvx2(const float *a, const float *b, const int count) {
        __m256 s0 = _mm256_setzero_ps();
        __m256 s1 = _mm256_setzero_ps();
        int i = 0;
        for (; i + 16 <= count; i += 16) {
            s0 = _mm256_fmadd_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i), s0);
            s1 = _mm256_fmadd_ps(_mm256_loadu_ps(a + i + 8), _mm256_loadu_ps(b + i + 8), s1);
        }
        if (i + 8 <= count) {
            s0 = _mm256_fmadd_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i), s0);
            i += 8;
        }
        float sum = sum256(_mm256_add_ps(s0, s1));
        _mm256_zeroupper();
        for (; i < count; ++i) {
            sum += a[i] * b[i];
        }
        return sum;
    }
#endif

#if TRE_DSP_AVX512
    TRE_TARGET_AVX512 float dotAnyAvx512(const float *a, const float *b, const int count) {
        __m512 s0 = _mm512_setzero_ps();
        __m512 s1 = _mm512_setzero_ps();
        int i = 0;
        for (; i + 32 <= count; i += 32) {
            s0 = _mm512_fmadd_ps(_mm512_loadu_ps(a + i), _mm512_loadu_ps(b + i), s0);
            s1 = _mm512_fmadd_ps(_mm512_loadu_ps(a + i + 16), _mm512_loadu_ps(b + i + 16), s1);
        }
        if (i + 16 <= count) {
            s0 = _mm512_fmadd_ps(_mm512_loadu_ps(a + i), _mm512_loadu_ps(b + i), s0);
            i += 16;
        }
        float sum = _mm512_reduce_add_ps(_mm512_add_ps(s0, s1));
        if (i + 8 <= count) {
            sum += sum256(_mm256_mul_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
            i += 8;
        }
        _mm256_zeroupper();
        for (; i < count; ++i) {
            sum += a[i] * b[i];
        }
        return sum;
    }
#endif
}

float dotProduct(const float *a, const float *b, const int count) {
    switch (static_cast<SimdLevel>(simdState().active.load(std::memory_order_relaxed))) {
#if TRE_DSP_AVX512
        case SimdLevel::avx512:
            return dotAnyAvx512(a, b, count);
#endif
#if TRE_DSP_AVX2
        case SimdLevel::avx2:
            return dotAnyAvx2(a, b, count);
#endif
#if TRE_DSP_SSE
        case SimdLevel::sse:
            return dotAnySse(a, b, count);
#endif
        default:
            return dotAnyScalar(a, b, count);
    }
}

SimdLevel detectedSimdLevel() {
    return simdState().detected;
}

SimdLevel activeSimdLevel() {
    return static_cast<SimdLevel>(simdState().active.load(std::memory_order_relaxed));
}

SimdLevel setSimdLevel(const SimdLevel level) {
    const int requested = std::max(static_cast<int>(SimdLevel::scalar), static_cast<int>(level));
    const SimdLevel chosen = static_cast<SimdLevel>(std::min(requested, static_cast<int>(detectedSimdLevel())));
    simdState().active.store(static_cast<int>(chosen), std::memory_order_relaxed);
    return chosen;
}

const char *simdLevelName(const SimdLevel level) {
    switch (level) {
        case SimdLevel::sse: return "SSE";
        case SimdLevel::avx2: return "AVX2+FMA";
        case SimdLevel::avx512: return "AVX-512";
        case SimdLevel::scalar:
        default: return "scalar";
    }
}

float hrtfItd(const HeadVector &direction) {
    const GridBlend blend = gridBlend(direction);
    float itd = 0.0f;
    for (int i = 0; i < 4; ++i) {
        itd += blend.weight[i] * hrtf::kItd[blend.index[i]];
    }
    return itd;
}

void hrtfLeftEar(const HeadVector &direction, float *filter) {
    const GridBlend blend = gridBlend(direction);
    std::fill(filter, filter + hrtf::kTaps, 0.0f);
    for (int i = 0; i < 4; ++i) {
        if (blend.weight[i] < 1e-6f) {
            continue;
        }
        const float scale = blend.weight[i] * hrtf::kFilterScale;
        const int16_t *row = hrtf::kFilters + static_cast<size_t>(blend.index[i]) * hrtf::kTaps;
        for (int t = 0; t < hrtf::kTaps; ++t) {
            filter[t] += scale * static_cast<float>(row[t]);
        }
    }
}

// ----------------------------------------------------------------------------------------- Binaural

Binaural::Binaural() {
    reset();
}

void Binaural::reset() {
    m_primed = false;
    m_targetDirection = HeadVector{};
    m_direction = HeadVector{};
    m_targetDistance = m_distance = 1.0f;
    m_targetGain = 0.0f;
    m_gain[0] = m_gain[1] = 0.0f;
    m_nearGain[0] = m_nearGain[1] = 1.0f;
    m_targetDelay[0] = m_targetDelay[1] = 0.0f;
    m_delay[0] = m_delay[1] = 0.0f;
    m_cutoff = 20000.0f;
    m_tone.setCutoff(kSampleRate);
    m_toneCutoff = -1.0f;
    m_tone.reset();
    m_mono.fill(0.0f);
    m_monoPos = 0;
    for (auto &line : m_line) {
        line.fill(0.0f);
    }
    for (auto &filter : m_filter) {
        filter.taps.fill(0.0f);
    }
    for (auto &filter : m_previous) {
        filter.taps.fill(0.0f);
    }
    m_filterDirection[0] = m_filterDirection[1] = HeadVector{};
    m_crossfade = false;
    m_filterUpdates = 0;
    m_updated = false;
}

Binaural::FixedDelay Binaural::fixedDelay(const float delay) {
    // The read position is m_monoPos - delay with a whole m_monoPos, so floor(m_monoPos - delay) = m_monoPos + floor(-delay)
    // and the fraction is the same for every sample: the Catmull-Rom polynomial becomes 4 fixed weights.
    const float position = -delay;
    const float floorPosition = std::floor(position);
    const float t = position - floorPosition;
    const float t2 = t * t;
    const float t3 = t2 * t;
    FixedDelay fixed;
    fixed.offset = static_cast<int>(floorPosition);
    fixed.weight[0] = -0.5f * t + t2 - 0.5f * t3;      // x[-1]
    fixed.weight[1] = 1.0f - 2.5f * t2 + 1.5f * t3;    // x[0]
    fixed.weight[2] = 0.5f * t + 2.0f * t2 - 1.5f * t3; // x[1]
    fixed.weight[3] = -0.5f * t2 + 0.5f * t3;          // x[2]
    return fixed;
}

float Binaural::readFixed(const FixedDelay &fixed) const {
    constexpr int mask = kHistory - 1;
    const int i0 = m_monoPos + fixed.offset;
    return fixed.weight[0] * m_mono[(i0 - 1) & mask] + fixed.weight[1] * m_mono[i0 & mask]
        + fixed.weight[2] * m_mono[(i0 + 1) & mask] + fixed.weight[3] * m_mono[(i0 + 2) & mask];
}

float Binaural::readDelayed(const float delay) const {
    // 4-point cubic (Catmull-Rom) interpolation; delay >= kBaseDelay keeps all points in the past.
    const float position = static_cast<float>(m_monoPos) - delay;
    const float floorPosition = std::floor(position);
    const float t = position - floorPosition;
    const int i0 = static_cast<int>(floorPosition);
    constexpr int mask = kHistory - 1;
    const float xm1 = m_mono[(i0 - 1) & mask];
    const float x0 = m_mono[i0 & mask];
    const float x1 = m_mono[(i0 + 1) & mask];
    const float x2 = m_mono[(i0 + 2) & mask];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

void Binaural::updateFilters(const bool snap) {
    // Everything below follows from the direction and the distance only: nothing to do while neither moves
    // (a still voice), which saves the table lookups, trigonometry and square roots every block. Both stop
    // changing once they have glided to their target (or as close as float rounding gets), so this also holds
    // shortly after a voice stops moving.
    if (!snap && m_updated && m_direction.x == m_updatedDirection.x && m_direction.y == m_updatedDirection.y
        && m_direction.z == m_updatedDirection.z && m_distance == m_updatedDistance) {
        return;
    }
    m_updated = true;
    m_updatedDirection = m_direction;
    m_updatedDistance = m_distance;

    const float distance = std::max(kMinDistance, m_distance);
    const HeadVector &centre = m_direction;

    // Interaural time difference from the head centre direction: delay the far ear.
    const float itd = hrtfItd(centre) * kSampleRate;
    m_targetDelay[0] = std::max(0.0f, itd);
    m_targetDelay[1] = std::max(0.0f, -itd);

    // Close to the head each ear sees the source from its own direction and distance (acoustic parallax).
    // The measurements were made at 1.2 m, so nothing changes beyond that.
    const float parallax = clamp01(1.0f - distance / kHrtfDistance);
    HeadVector earDirection[2];
    for (int ear = 0; ear < 2; ++ear) {
        const float earX = ear == 0 ? -kEarOffset : kEarOffset;
        HeadVector v{ centre.x * distance - earX * parallax, centre.y * distance, centre.z * distance };
        if (!normalizeHead(v)) {
            v = centre;
        }
        earDirection[ear] = v;
        if (distance < kHrtfDistance) {
            const auto earDistance = [&](const float d) {
                const float dx = centre.x * d - earX;
                return std::sqrt(dx * dx + centre.y * d * centre.y * d + centre.z * d * centre.z * d);
            };
            const float ratio = (distance * earDistance(kHrtfDistance)) / (kHrtfDistance * std::max(0.02f, earDistance(distance)));
            m_nearGain[ear] = std::min(4.0f, std::max(0.25f, ratio));
        } else {
            m_nearGain[ear] = 1.0f;
        }
    }

    if (!snap && dotHead(earDirection[0], m_filterDirection[0]) > kFilterChange
        && dotHead(earDirection[1], m_filterDirection[1]) > kFilterChange) {
        return;
    }

    m_previous = m_filter;
    std::array<float, hrtf::kTaps> response{};
    for (int ear = 0; ear < 2; ++ear) {
        HeadVector lookup = earDirection[ear];
        if (ear == 1) {
            lookup.x = -lookup.x; // right ear = left ear of the mirrored direction
        }
        hrtfLeftEar(lookup, response.data());
        for (int t = 0; t < hrtf::kTaps; ++t) {
            m_filter[ear].taps[t] = response[hrtf::kTaps - 1 - t];
        }
        m_filterDirection[ear] = earDirection[ear];
    }
    m_crossfade = !snap;
    ++m_filterUpdates;
}

void Binaural::process(const float *mono, float *left, float *right, const int frames, const HeadVector &direction,
    const float distance, const float gain, const float cutoff, const float strength, const float *pan) {
    const DenormalGuard denormals; // see AudioDsp.h: no denormal slowdown in fading filters
    if (frames <= 0 || mono == nullptr || left == nullptr || right == nullptr) {
        return;
    }
    HeadVector target = direction;
    if (!normalizeHead(target)) {
        target = m_primed ? m_targetDirection : HeadVector{};
    }
    m_targetDirection = target;
    m_targetDistance = std::isfinite(distance) ? std::max(kMinDistance, distance) : m_targetDistance;
    m_targetGain = std::isfinite(gain) ? std::max(0.0f, gain) : 0.0f;
    const float targetCutoff = std::min(20000.0f, std::max(200.0f, std::isfinite(cutoff) ? cutoff : 20000.0f));

    if (!m_primed) {
        m_direction = m_targetDirection;
        m_distance = m_targetDistance;
        m_cutoff = targetCutoff;
        updateFilters(true);
        m_delay[0] = m_targetDelay[0];
        m_delay[1] = m_targetDelay[1];
        m_gain[0] = m_targetGain * m_nearGain[0];
        m_gain[1] = m_targetGain * m_nearGain[1];
        m_primed = true;
    }

    for (int start = 0; start < frames; start += kBlock) {
        // Glide towards the latest direction and distance (the game sends them about every 60 ms).
        m_direction = rotateTowards(m_direction, m_targetDirection, kDirectionSmooth);
        m_distance += (m_targetDistance - m_distance) * kDirectionSmooth;
        m_cutoff = glideCutoff(m_cutoff, targetCutoff);
        if (m_cutoff != m_toneCutoff) {
            m_tone.setCutoff(m_cutoff);
            m_toneCutoff = m_cutoff;
        }
        const bool bypassTone = m_cutoff >= 15500.0f && targetCutoff >= 15500.0f;

        updateFilters(false);

        const int count = std::min(frames - start, kBlock);
        float gainFrom[2], gainTo[2];
        for (int ear = 0; ear < 2; ++ear) {
            gainFrom[ear] = m_gain[ear];
            const float target = m_targetGain * m_nearGain[ear];
            gainTo[ear] = m_gain[ear] + (target - m_gain[ear]) * kGainSmooth;
            if (target == 0.0f && gainTo[ear] < kSilentGain) {
                // Let a voice fading to mute reach true silence, so the block below can skip it. Only when fading
                // out: a voice coming back with a very small gain must be able to rise from zero.
                gainTo[ear] = 0.0f;
            }
        }
        // Silent for the whole block (muted, deaf, out of range): the output is zero, so skip the convolution
        // (most of the CPU time). The delay lines keep running, so the voice comes back cleanly.
        const bool silent = gainFrom[0] == 0.0f && gainTo[0] == 0.0f && gainFrom[1] == 0.0f && gainTo[1] == 0.0f;

        // A delay that has reached its target stays put for the whole block: read it with fixed weights
        bool steady[2];
        FixedDelay fixed[2];
        for (int ear = 0; ear < 2; ++ear) {
            steady[ear] = std::fabs(m_targetDelay[ear] - m_delay[ear]) <= kDelaySettled;
            if (steady[ear]) {
                m_delay[ear] = m_targetDelay[ear];
                fixed[ear] = fixedDelay(m_delay[ear] + kBaseDelay);
            }
        }

        // Tone and interaural delay per sample, into each ear's line after the kTaps - 1 samples kept from before
        for (int j = 0; j < count; ++j) {
            const float x = mono[start + j];
            const float toned = m_tone.process(x);
            m_monoPos = (m_monoPos + 1) & (kHistory - 1);
            m_mono[m_monoPos] = bypassTone ? x : toned;
            for (int ear = 0; ear < 2; ++ear) {
                float value;
                if (steady[ear]) {
                    value = readFixed(fixed[ear]);
                } else {
                    const float step = std::min(kDelayGlide, std::max(-kDelayGlide, m_targetDelay[ear] - m_delay[ear]));
                    m_delay[ear] += step;
                    value = readDelayed(m_delay[ear] + kBaseDelay);
                }
                m_line[ear][static_cast<size_t>(hrtf::kTaps - 1 + j)] = value;
            }
        }

        float *out[2] = { left + start, right + start };
        for (int ear = 0; ear < 2; ++ear) {
            if (silent) {
                std::fill(out[ear], out[ear] + count, 0.0f);
            } else {
                // HRTF for the whole block at once (with the crossfade from the previous filter when it changed)
                convolve(m_filter[ear].taps.data(), m_crossfade ? m_previous[ear].taps.data() : nullptr, m_line[ear].data(),
                    out[ear], count);
                const float gainStep = gainTo[ear] - gainFrom[ear];
                for (int j = 0; j < count; ++j) {
                    out[ear][j] *= gainFrom[ear] + gainStep * (static_cast<float>(j + 1) / static_cast<float>(count));
                }
            }
            // Mix from the FIR input so both paths share tone and the moving delay of this ear.
            if (pan && strength < 1.0f) {
                const float panGain = pan[ear] * (1.0f - strength);
                for (int j = 0; j < count; ++j) {
                    out[ear][j] = out[ear][j] * strength + m_line[ear][hrtf::kTaps - 1 + j] * panGain;
                }
            }
            // Keep the newest kTaps - 1 samples at the front for the next block
            auto &line = m_line[ear];
            std::copy(line.begin() + count, line.begin() + count + (hrtf::kTaps - 1), line.begin());
        }
        m_gain[0] = gainTo[0];
        m_gain[1] = gainTo[1];
        m_crossfade = false;
    }
}

// --------------------------------------------------------------------------------------------- Room

namespace {
    // Late reverb delay lines (samples, mutually prime, 21-51 ms).
    constexpr int kRoomLineLengths[8] = { 1013, 1259, 1453, 1667, 1867, 2063, 2267, 2459 };
    // Early reflections for a room of about 10 m, different for each ear: time (ms), gain. Scaled with the room size.
    constexpr float kEarlyLeft[8][2] = {
        { 3.1f, 0.80f }, { 7.9f, 0.62f }, { 11.3f, 0.50f }, { 17.6f, 0.42f },
        { 22.4f, 0.35f }, { 29.3f, 0.30f }, { 37.0f, 0.24f }, { 44.8f, 0.20f },
    };
    constexpr float kEarlyRight[8][2] = {
        { 4.6f, 0.75f }, { 9.4f, 0.62f }, { 13.9f, 0.48f }, { 15.2f, 0.45f },
        { 25.7f, 0.34f }, { 31.1f, 0.28f }, { 40.2f, 0.25f }, { 47.5f, 0.18f },
    };
    // Late reverb output signs per line, different for each ear (decorrelated stereo).
    constexpr float kLateLeft[8] = { 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f };
    constexpr float kLateRight[8] = { 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f };
    constexpr float kLateInput[8] = { 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, -1.0f };
    constexpr float kEnvironmentTime = 0.5f; // seconds to follow a change of surroundings

    inline void hadamard8(float *v) {
        for (int size = 1; size < 8; size *= 2) {
            for (int i = 0; i < 8; i += 2 * size) {
                for (int j = i; j < i + size; ++j) {
                    const float a = v[j];
                    const float b = v[j + size];
                    v[j] = a + b;
                    v[j + size] = a - b;
                }
            }
        }
        constexpr float norm = 0.35355339f; // 1 / sqrt(8)
        for (int i = 0; i < 8; ++i) {
            v[i] *= norm;
        }
    }
}

Room::Room() {
    m_input.assign(kInputLength, 0.0f);
    for (auto &line : m_lines) {
        line.assign(kLineLength, 0.0f);
    }
    for (int i = 0; i < kLines; ++i) {
        m_lineLength[i] = kRoomLineLengths[i];
    }
    m_send.reserve(4096);
    reset();
}

void Room::reset() {
    std::fill(m_input.begin(), m_input.end(), 0.0f);
    for (auto &line : m_lines) {
        std::fill(line.begin(), line.end(), 0.0f);
    }
    m_damping.fill(0.0f);
    m_inputPos = 0;
    m_linePos = 0;
    m_inputHighPass.highPass(150.0f, 0.7071f);
    m_inputLowPass.lowPass(6000.0f, 0.7071f);
    m_inputHighPass.reset();
    m_inputLowPass.reset();
    m_enclosure = m_targetEnclosure;
    m_size = m_targetSize;
    std::fill(m_send.begin(), m_send.end(), 0.0f);
    m_hasSend = false;
    m_idleSamples = 1 << 30;
}

void Room::setEnvironment(const float enclosure, const float size) {
    m_targetEnclosure = std::isfinite(enclosure) ? clamp01(enclosure) : 0.0f;
    m_targetSize = std::isfinite(size) ? std::min(60.0f, std::max(2.0f, size)) : 40.0f;
}

void Room::begin(const int frames) {
    m_send.assign(static_cast<size_t>(std::max(0, frames)), 0.0f);
    m_hasSend = false;
}

void Room::send(const float *mono, const int frames, const float gain) {
    if (mono == nullptr || !(gain > 0.0f) || !std::isfinite(gain)) {
        return;
    }
    const int count = std::min(frames, static_cast<int>(m_send.size()));
    for (int i = 0; i < count; ++i) {
        m_send[static_cast<size_t>(i)] += mono[i] * gain;
    }
    m_hasSend = m_hasSend || count > 0;
}

float Room::rt60() const {
    // Open field: a short faint tail. Enclosed: grows with the size of the space (5 m room 0.4 s, 20 m hall 1.0 s).
    const float enclosed = 0.2f + 0.04f * std::min(30.0f, m_size);
    return 0.35f + (enclosed - 0.35f) * m_enclosure;
}

float Room::wetLevel() const {
    return 0.04f + 0.14f * m_enclosure;
}

bool Room::process(float *left, float *right, const int frames) {
    const DenormalGuard denormals; // see AudioDsp.h: no denormal slowdown in fading filters
    if (frames <= 0 || left == nullptr || right == nullptr) {
        return false;
    }
    // Follow the surroundings even while nobody talks, so the first voice after a move indoors already sounds indoors.
    const float follow = 1.0f - std::exp(-static_cast<float>(frames) / (kEnvironmentTime * kSampleRate));
    m_enclosure += (m_targetEnclosure - m_enclosure) * follow;
    m_size += (m_targetSize - m_size) * follow;

    if (m_hasSend) {
        m_idleSamples = 0;
    } else {
        const int tail = static_cast<int>((rt60() + 0.25f) * kSampleRate);
        if (m_idleSamples > tail) {
            return false;
        }
        m_idleSamples += frames;
    }

    const float decay = rt60();
    std::array<float, kLines> feedback{};
    for (int i = 0; i < kLines; ++i) {
        feedback[i] = std::pow(10.0f, -3.0f * static_cast<float>(m_lineLength[i]) / (decay * kSampleRate));
    }
    const float dampingCoefficient = 1.0f - std::exp(-2.0f * kPi * (3500.0f + 2500.0f * (1.0f - m_enclosure)) / kSampleRate);
    const float wet = wetLevel();
    const float earlyLevel = 0.5f + 0.5f * m_enclosure;
    const float earlyScale = std::min(4.5f, std::max(0.3f, m_size / 10.0f)) * kSampleRate / 1000.0f;
    // The early reflection delays are fixed for this callback: split each into a whole number of samples behind the
    // write position and a fraction once here, instead of a floor and a conversion per tap per sample.
    struct EarlyTap {
        int offset;     // read position = write position + offset (negative: in the past)
        float fraction; // linear interpolation towards the next newer sample
        float gain;
    };
    EarlyTap tapLeft[kEarlyTaps];
    EarlyTap tapRight[kEarlyTaps];
    const auto makeTap = [](const float delay, const float gain) {
        const float position = -delay;
        const float floorPosition = std::floor(position);
        return EarlyTap{ static_cast<int>(floorPosition), position - floorPosition, gain };
    };
    for (int k = 0; k < kEarlyTaps; ++k) {
        tapLeft[k] = makeTap(kEarlyLeft[k][0] * earlyScale, kEarlyLeft[k][1]);
        tapRight[k] = makeTap(kEarlyRight[k][0] * earlyScale, kEarlyRight[k][1]);
    }
    const auto readInput = [this](const EarlyTap &tap) {
        constexpr int mask = kInputLength - 1;
        const int i0 = m_inputPos + tap.offset;
        const float a = m_input[static_cast<size_t>(i0 & mask)];
        const float b = m_input[static_cast<size_t>((i0 + 1) & mask)];
        return a + (b - a) * tap.fraction;
    };

    constexpr int inputMask = kInputLength - 1;
    constexpr int lineMask = kLineLength - 1;
    static_assert((kInputLength & inputMask) == 0 && (kLineLength & lineMask) == 0, "room buffers must be powers of two");
    const int sendCount = static_cast<int>(m_send.size());
    for (int f = 0; f < frames; ++f) {
        const float raw = (m_hasSend && f < sendCount) ? m_send[static_cast<size_t>(f)] : 0.0f;
        const float x = m_inputLowPass.process(m_inputHighPass.process(raw));
        m_inputPos = (m_inputPos + 1) & inputMask;
        m_input[static_cast<size_t>(m_inputPos)] = x;

        float earlyLeft = 0.0f;
        float earlyRight = 0.0f;
        for (int k = 0; k < kEarlyTaps; ++k) {
            earlyLeft += tapLeft[k].gain * readInput(tapLeft[k]);
            earlyRight += tapRight[k].gain * readInput(tapRight[k]);
        }

        // Late reverb: 8-line feedback delay network, Hadamard mixing, high frequencies decay faster.
        float v[kLines];
        for (int i = 0; i < kLines; ++i) {
            const float delayed = m_lines[static_cast<size_t>(i)][static_cast<size_t>((m_linePos - m_lineLength[i]) & lineMask)];
            m_damping[i] += dampingCoefficient * (delayed - m_damping[i]);
            v[i] = m_damping[i];
        }
        float lateLeft = 0.0f;
        float lateRight = 0.0f;
        for (int i = 0; i < kLines; ++i) {
            lateLeft += kLateLeft[i] * v[i];
            lateRight += kLateRight[i] * v[i];
        }
        hadamard8(v);
        const float diffuseInput = 0.35f * (x + 0.5f * (earlyLeft + earlyRight));
        for (int i = 0; i < kLines; ++i) {
            m_lines[static_cast<size_t>(i)][static_cast<size_t>(m_linePos)] = feedback[i] * v[i] + kLateInput[i] * diffuseInput;
        }
        m_linePos = (m_linePos + 1) & lineMask;

        left[f] = wet * (earlyLevel * earlyLeft + 0.5f * lateLeft);
        right[f] = wet * (earlyLevel * earlyRight + 0.5f * lateRight);
    }
    m_hasSend = false;
    return true;
}

} // namespace dsp
} // namespace tre
