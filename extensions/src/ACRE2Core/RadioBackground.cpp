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
    // Full (nobody is transmitting, or the consumer stalled): drop the new audio and tell the consumer, which then
    // throws the old audio away instead of playing it late
    const int space = static_cast<int>(kCapacity - (std::min)(used, static_cast<uint32_t>(kCapacity)));
    const int toWrite = (std::min)(count, space);
    for (int i = 0; i < toWrite; ++i) {
        m_buffer[(write + static_cast<uint32_t>(i)) & (kCapacity - 1)] = samples[i];
    }
    m_write.store(write + static_cast<uint32_t>(toWrite), std::memory_order_release);
    if (toWrite < count) {
        m_overflow.store(true, std::memory_order_release);
    }
}

int BackgroundRing::available() const {
    return static_cast<int>(m_write.load(std::memory_order_acquire) - m_read.load(std::memory_order_relaxed));
}

void BackgroundRing::flush() {
    m_overflow.store(false, std::memory_order_relaxed);
    m_read.store(m_write.load(std::memory_order_acquire), std::memory_order_release);
    m_primed = false;
}

int BackgroundRing::pop(float *out, const int count, uint32_t *first) {
    if (out == nullptr || count <= 0) {
        return 0;
    }
    if (m_overflow.exchange(false, std::memory_order_acq_rel)) {
        // The buffer ran full and audio was dropped: what is in it is old, start over with fresh audio
        flush();
    }
    uint32_t read = m_read.load(std::memory_order_relaxed);
    const uint32_t write = m_write.load(std::memory_order_acquire);
    int buffered = static_cast<int>(write - read);
    if (first != nullptr) {
        *first = read;
    }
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
    if (first != nullptr) {
        *first = read;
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

void BackgroundFeed::restart(BackgroundRing &ring) {
    ring.flush();
    m_leveller.reset();
    m_open = false;
    m_openedAt = m_closedAt = ring.writePosition();
}

void BackgroundFeed::read(BackgroundRing &ring, float *out, const int count, bool open, const float gain, const bool send) {
    if (out == nullptr || count <= 0) {
        return;
    }
    if (!send) {
        // Keep the ring moving (fresh audio when sending resumes), send silence, fade in again afterwards
        ring.pop(out, count);
        std::memset(out, 0, sizeof(float) * static_cast<size_t>(count));
        m_leveller.reset();
        open = false;
    }
    // Where in the captured sound the gate changed: everything pushed so far was captured before this moment
    if (open != m_open) {
        m_open = open;
        (open ? m_openedAt : m_closedAt) = ring.writePosition();
    }
    if (!send) {
        m_leveller.setTarget(false, gain);
        m_leveller.process(out, count);
        return;
    }
    // Admitted: captured after the gate last opened and, while it is closed, before it closed. Positions only grow,
    // so that is one run [admitFrom, admitTo) of the block; everything else is silenced.
    uint32_t first = 0;
    const int got = ring.pop(out, count, &first);
    int admitFrom = 0;
    while (admitFrom < got && static_cast<int32_t>(first + static_cast<uint32_t>(admitFrom) - m_openedAt) < 0) {
        ++admitFrom;
    }
    int admitTo = got;
    if (!m_open) {
        admitTo = admitFrom;
        while (admitTo < got && static_cast<int32_t>(first + static_cast<uint32_t>(admitTo) - m_closedAt) < 0) {
            ++admitTo;
        }
    }
    std::fill(out, out + admitFrom, 0.0f);
    std::fill(out + admitTo, out + count, 0.0f);
    m_leveller.setTarget(open, gain);
    if (open) {
        // The fade-in runs over real sound only: not over the silence while the buffer fills at the start of a
        // transmission or over silenced audio from before the gate opened (the sound would start with a click)
        m_leveller.process(out + admitFrom, admitTo - admitFrom);
    } else {
        // Fading out: the gain falls over the whole block, so it is down when the gate opens again
        m_leveller.process(out, count);
    }
}

void BandMeter::add(const float *samples, const int count) {
    if (samples == nullptr || count <= 0) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        const float x = std::isfinite(samples[i]) ? samples[i] : 0.0f;
        m_peak = (std::max)(m_peak, std::fabs(x));
        m_sumSquares += static_cast<double>(x) * x;
    }
    m_frames += count;
}

void BandMeter::add(const short *samples, const int count) {
    if (samples == nullptr || count <= 0) {
        return;
    }
    constexpr float kScale = 1.0f / 32767.0f;
    for (int i = 0; i < count; ++i) {
        const float x = static_cast<float>(samples[i]) * kScale;
        m_peak = (std::max)(m_peak, std::fabs(x));
        m_sumSquares += static_cast<double>(x) * x;
    }
    m_frames += count;
}

float BandMeter::peakDb() const {
    return m_peak > 0.0f ? (std::max)(kSilence, 20.0f * std::log10(m_peak)) : kSilence;
}

float BandMeter::rmsDb() const {
    if (m_frames <= 0 || m_sumSquares <= 0.0) {
        return kSilence;
    }
    const double rms = std::sqrt(m_sumSquares / static_cast<double>(m_frames));
    return (std::max)(kSilence, static_cast<float>(20.0 * std::log10(rms)));
}

} // namespace dsp
} // namespace tre
