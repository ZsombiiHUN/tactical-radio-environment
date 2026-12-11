#include "RadioBackground.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace tre {
namespace dsp {

namespace {
    constexpr double kRate = 48000.0;
    constexpr double kTwoPi = 6.283185307179586476925286766559;

    // Soft limit near 16-bit full scale: voice and game sound together must not wrap around.
    inline short toSample(double value) {
        constexpr double kKnee = 29000.0;
        constexpr double kRoom = 32767.0 - kKnee;
        const double magnitude = std::fabs(value);
        if (magnitude > kKnee) {
            const double limited = kKnee + kRoom * std::tanh((magnitude - kKnee) / kRoom);
            value = value < 0.0 ? -limited : limited;
        }
        return static_cast<short>(std::lrint(value));
    }
}

void Phasor::setFrequency(const double frequency) {
    m_stepCos = std::cos(kTwoPi * frequency / kRate);
    m_stepSin = std::sin(kTwoPi * frequency / kRate);
}

void Phasor::reset() {
    m_cos = 1.0;
    m_sin = 0.0;
    m_count = 0;
}

void Phasor::renormalise() {
    const double scale = 1.0 / std::sqrt(m_cos * m_cos + m_sin * m_sin);
    m_cos *= scale;
    m_sin *= scale;
    m_count = 0;
}

BackgroundEncoder::BackgroundEncoder() {
    for (auto &filter : m_voice) {
        filter.setup(background::kVoiceLowPass);
    }
    m_lowPassI.setup(background::kWeaverLowPass);
    m_lowPassQ.setup(background::kWeaverLowPass);
    m_down.setFrequency(background::kBandCentre);
    m_up.setFrequency(background::kShift + background::kBandCentre);
}

void BackgroundEncoder::reset() {
    for (auto &filter : m_voice) {
        filter.reset();
    }
    m_lowPassI.reset();
    m_lowPassQ.reset();
    m_down.reset();
    m_up.reset();
}

void BackgroundEncoder::process(short *samples, const int frames, const int channels, const float *game) {
    if (samples == nullptr || frames <= 0 || channels <= 0) {
        return;
    }
    const int processed = (std::min)(channels, 2);
    for (int i = 0; i < frames; ++i) {
        // Weaver modulator: the band centre to 0 Hz, low-pass to half the band (removes everything outside it), then
        // up to the shift plus the band centre, keeping only the upper sideband: game frequency f ends up at shift + f.
        const double x = game != nullptr ? static_cast<double>(game[i]) : 0.0;
        m_down.step();
        m_up.step();
        const double in = m_lowPassI.process(x * m_down.cosine());
        const double quadrature = m_lowPassQ.process(x * m_down.sine());
        const double shifted = 2.0 * (in * m_up.cosine() + quadrature * m_up.sine()) * 32767.0;

        short *frame = samples + static_cast<ptrdiff_t>(i) * channels;
        for (int c = 0; c < processed; ++c) {
            frame[c] = toSample(m_voice[c].process(static_cast<double>(frame[c])) + shifted);
        }
        for (int c = processed; c < channels; ++c) {
            frame[c] = frame[0];
        }
    }
}

BackgroundDecoder::BackgroundDecoder() {
    m_voice.setup(background::kListenerLowPass);
    m_lowPassI.setup(background::kWeaverLowPass);
    m_lowPassQ.setup(background::kWeaverLowPass);
    m_down.setFrequency(background::kShift + background::kBandCentre);
    m_up.setFrequency(background::kBandCentre);
}

void BackgroundDecoder::reset() {
    m_voice.reset();
    m_lowPassI.reset();
    m_lowPassQ.reset();
    m_down.reset();
    m_up.reset();
}

void BackgroundDecoder::process(const short *in, const int frames, const int channels, short *voice, short *game) {
    if (in == nullptr || frames <= 0 || channels <= 0) {
        return;
    }
    for (int i = 0; i < frames; ++i) {
        const double x = static_cast<double>(in[static_cast<ptrdiff_t>(i) * channels]);
        voice[i] = toSample(m_voice.process(x));
        m_down.step();
        m_up.step();
        const double inPhase = m_lowPassI.process(x * m_down.cosine());
        const double quadrature = m_lowPassQ.process(x * m_down.sine());
        game[i] = toSample(2.0 * (inPhase * m_up.cosine() + quadrature * m_up.sine()));
    }
}

void BackgroundRing::push(const float *samples, const int count) {
    if (samples == nullptr || count <= 0) {
        return;
    }
    const uint32_t write = m_write.load(std::memory_order_relaxed);
    const uint32_t read = m_read.load(std::memory_order_acquire);
    const uint32_t used = write - read;
    // Full (nobody is transmitting, so nobody reads): drop the new audio, the consumer flushes before it starts
    const int space = static_cast<int>(kCapacity - (std::min)(used, static_cast<uint32_t>(kCapacity)));
    const int toWrite = (std::min)(count, space);
    for (int i = 0; i < toWrite; ++i) {
        m_buffer[(write + static_cast<uint32_t>(i)) & (kCapacity - 1)] = samples[i];
    }
    m_write.store(write + static_cast<uint32_t>(toWrite), std::memory_order_release);
}

int BackgroundRing::available() const {
    return static_cast<int>(m_write.load(std::memory_order_acquire) - m_read.load(std::memory_order_relaxed));
}

void BackgroundRing::flush() {
    m_read.store(m_write.load(std::memory_order_acquire), std::memory_order_release);
    m_primed = false;
}

int BackgroundRing::pop(float *out, const int count) {
    if (out == nullptr || count <= 0) {
        return 0;
    }
    uint32_t read = m_read.load(std::memory_order_relaxed);
    const uint32_t write = m_write.load(std::memory_order_acquire);
    int buffered = static_cast<int>(write - read);
    if (!m_primed) {
        if (buffered < kTargetLatency) {
            std::memset(out, 0, sizeof(float) * static_cast<size_t>(count));
            return 0;
        }
        m_primed = true;
    }
    if (buffered > kMaxLatency) {
        // Fell behind: jump to the target delay
        read = write - static_cast<uint32_t>(kTargetLatency);
        buffered = kTargetLatency;
    }
    const int toRead = (std::min)(count, buffered);
    for (int i = 0; i < toRead; ++i) {
        out[i] = m_buffer[(read + static_cast<uint32_t>(i)) & (kCapacity - 1)];
    }
    if (toRead < count) {
        // Ran dry: silence, then wait for the buffer to fill up again
        std::memset(out + toRead, 0, sizeof(float) * static_cast<size_t>(count - toRead));
        m_primed = false;
    }
    m_read.store(read + static_cast<uint32_t>(toRead), std::memory_order_release);
    return toRead;
}

void BackgroundLeveller::reset() {
    m_targetGain = 0.0f;
    m_gain = 0.0f;
    m_envelope = 0.0f;
}

void BackgroundLeveller::setTarget(const bool open, const float gain) {
    m_targetGain = (open && std::isfinite(gain)) ? (std::min)((std::max)(gain, 0.0f), 16.0f) : 0.0f;
}

void BackgroundLeveller::process(float *samples, const int count) {
    if (samples == nullptr) {
        return;
    }
    // Gain glides in about 30 ms (no clicks when the gate opens or closes); the limiter's envelope falls by half in
    // about 70 ms after a peak.
    constexpr float kGainStep = 1.0f / (0.03f * 48000.0f);
    constexpr float kRelease = 0.99979f;
    for (int i = 0; i < count; ++i) {
        m_gain += (m_targetGain - m_gain) * kGainStep;
        float x = samples[i] * m_gain;
        if (!std::isfinite(x)) {
            x = 0.0f;
        }
        const float magnitude = std::fabs(x);
        m_envelope = (std::max)(magnitude, m_envelope * kRelease);
        if (m_envelope > kPeak) {
            x *= kPeak / m_envelope;
        }
        samples[i] = x;
    }
}

} // namespace dsp
} // namespace tre
