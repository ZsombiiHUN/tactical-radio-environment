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

int BackgroundRing::pop(float *out, const int count, uint32_t *first, const int primeSamples) {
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
        if (buffered < primeSamples) {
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

namespace {
    // One-pole smoothing coefficient for a time constant in seconds
    inline float smoothing(const double seconds) {
        return static_cast<float>(1.0 - std::exp(-1.0 / (seconds * kRate)));
    }
    inline float fromDb(const float decibels) {
        return std::pow(10.0f, decibels / 20.0f);
    }
}

void BackgroundShaper::restart() {
    m_voiceFast = 0.0f;
    m_voiceFrame = 0.0f;
    m_voicePeakFrame = 0.0f;
    m_voiceFrameSamples = 0;
    m_speakingHold = 0;
    // The missed-speech count and the lowered threshold are kept, like the learned voice: a quiet talker who makes
    // short transmissions is still learned. The microphone window starts again (no silence before the button).
    m_micWindowPos = 0;
    m_micWindowFill = 0;
    m_carriedBass = m_carriedBass2 = 0.0f;
    m_gamePower = 0.0f;
    m_gameEnvelope = 0.0f;
    m_gameSlow = 0.0f;
    m_onsetHold = 0;
    std::fill(std::begin(m_lookahead), std::end(m_lookahead), 0.0f);
    m_lookaheadPos = 0;
    restartFloor();
    m_gameOpen = false;
    m_headsetGain = 1.0f;
    m_steadyGain = 1.0f;
    m_duckGain = 1.0f;
    m_peakEnvelope = 0.0f;
}

void BackgroundShaper::restartFloor() {
    m_bass = m_bassPower = m_bassAverage = m_delayedBass = m_residualBass = m_blastMix = 0.0f;
    m_blastNear = m_blastDull = m_blastDull2 = m_blastPower = m_blastCrack = 0.0f;
    m_blastHold = 0;
    m_blastWarmup = kWarmupFrames * kFrame;
    for (float &minimum : m_floorMin) {
        minimum = kNoFloor;
    }
    m_floorCurrent = kNoFloor;
    m_floorFrames = 0;
    m_floorPart = 0;
    m_floorWarmup = kWarmupFrames;
    m_silentFrames = 0;
    m_settle = kSettle;
}

BackgroundShaper::VoiceLimits BackgroundShaper::voiceLimits(const float scale) const {
    constexpr float kSpeakingBelowDb = 20.0f;
    const float thresholdDb = (std::min)(m_voiceDb, m_quietSpeechDb) - kSpeakingBelowDb;
    return {
        std::pow(10.0f, thresholdDb / 10.0f),
        fromDb(m_voiceDb - kSteadyBelowVoiceDb) * scale,
        (std::min)(fromDb(m_voicePeakDb - kPeakBelowVoicePeakDb) * scale, BackgroundLeveller::kPeak)
    };
}

// Return true when the voice estimate or speech threshold changes.
bool BackgroundShaper::learnVoiceFrame(const float speakingPower) {
    // Voice levels are learned per 10 ms frame of speech, in decibels: up in about 0.2 s, down in about 1 s, so they
    // sit near the louder part of the speech and a much quieter or louder talker is followed within seconds (speech
    // more than kSpeakingBelowDb under the learned level brings the threshold down first: kMissedFrames)
    static const float kLearnUp = static_cast<float>(1.0 - std::exp(-0.01 / 0.2));
    static const float kLearnDown = static_cast<float>(1.0 - std::exp(-0.01 / 1.0));
    // The first second of speech of the session: from the default to this talker quickly
    static const float kLearnFirst = static_cast<float>(1.0 - std::exp(-0.01 / 0.1));
    static constexpr int kFirstFrames = 100;
    // Speech missed by the threshold: a frame over the gate and kModulationDb over the quietest frame of the last
    // 0.5 s (speech rises and falls between syllables, steady microphone noise does not). After this many of them
    // with no speech caught in between, the threshold comes down to their level: quickly while the talker's level
    // is still being learned for the first time, after a second of missed speech later on (not for a quieter word).
    constexpr float kModulationDb = 6.0f;
    constexpr int kMissedFramesFirst = 10;
    constexpr int kMissedFrames = 100;
    constexpr int kQuietSpeechFrames = 100;         // then 1 s of speech learned: the threshold follows the voice again

    auto learn = [this](float &value, const float measured) {
        const float rate = m_learnedFrames < kFirstFrames ? kLearnFirst : (measured > value ? kLearnUp : kLearnDown);
        value += (measured - value) * rate;
    };
    const float power = m_voiceFrame / static_cast<float>(kFrame);
    const float powerDb = 10.0f * std::log10((std::max)(power, 1e-12f));
    // Compare against up to 500 ms from this transmission. Start after 50 ms
    // so short calls can contribute evidence without comparing separate calls.
    constexpr int kMinHistoryFrames = 5;
    const bool haveHistory = m_micWindowFill >= kMinHistoryFrames;
    float recentMinDb = powerDb;
    for (int k = 0; k < m_micWindowFill; ++k) {
        recentMinDb = (std::min)(recentMinDb, m_micWindow[k]);
    }
    m_micWindow[m_micWindowPos] = powerDb;
    m_micWindowPos = (m_micWindowPos + 1) % kMicWindow;
    m_micWindowFill = (std::min)(m_micWindowFill + 1, kMicWindow);
    if (power > kVoiceGate && power > speakingPower) {
        learn(m_voiceDb, powerDb);
        learn(m_voicePeakDb, 20.0f * std::log10((std::max)(m_voicePeakFrame, 1e-6f)));
        m_voiceDb = (std::min)((std::max)(m_voiceDb, -45.0f), -6.0f);
        if (m_learnedFrames < kFirstFrames) {
            ++m_learnedFrames;
        }
        m_voicePeakDb = (std::min)((std::max)(m_voicePeakDb, m_voiceDb), 0.0f);
        m_missedFrames = 0;
        m_missedPeakDb = -120.0f;
        // The lowered threshold has done its job once the learned level is down to the missed speech, or
        // after a second of speech learned (a loud talker again later is not held to the quiet threshold)
        if (m_quietSpeechDb != kNoQuietSpeech && (m_voiceDb <= m_quietSpeechDb || ++m_quietSpeechFrames >= kQuietSpeechFrames)) {
            m_quietSpeechDb = kNoQuietSpeech;
            m_quietSpeechFrames = 0;
        }
        return true;
    } else if (power > kVoiceGate && haveHistory && powerDb >= recentMinDb + kModulationDb) {
        // Sounds like speech, but under the threshold
        m_missedPeakDb = (std::max)(m_missedPeakDb, powerDb);
        if (++m_missedFrames >= (m_learnedFrames < kFirstFrames ? kMissedFramesFirst : kMissedFrames)) {
            m_quietSpeechDb = m_missedPeakDb;
            m_quietSpeechFrames = 0;
            m_missedFrames = 0;
            m_missedPeakDb = -120.0f;
            return true;
        }
    }
    return false;
}

void BackgroundShaper::updateFloor() {
    constexpr int kPartFrames = 19;                  // 190 ms, kFloorParts parts = 1.5 s
    // Steady part of the game sound: minimum statistics (minimum of the 20 ms power over the last 1.5 s).
    // Shots and bangs hardly move it, rotors, engines and wind are it.
    // Not while the sound is still fading in after silence (start of a transmission, the gate opening
    // again): the rising level would pass for a low floor and let the drone through at full level. Not
    // while the gate is closed either: the fading sound would pass for a low floor after it opens again.
    // Silence that lasts is the floor, though: a shot out of it is no steady sound. Shorter silence is a gap in the
    // captured sound.
    constexpr int kSilence = 20;
    m_silentFrames = m_gameOpen && m_gamePower <= kGameGate ? (std::min)(m_silentFrames + 1, kSilence) : 0;
    if (m_silentFrames >= kSilence) {
        m_floorWarmup = 0;
        m_floorCurrent = (std::min)(m_floorCurrent, m_gamePower);
    } else if (!m_gameOpen || m_gamePower <= kGameGate) {
        m_floorWarmup = kWarmupFrames;
    } else if (m_floorWarmup > 0) {
        --m_floorWarmup;
    } else {
        m_floorCurrent = (std::min)(m_floorCurrent, m_gamePower);
    }
    if (++m_floorFrames >= kPartFrames) {
        m_floorFrames = 0;
        m_floorMin[m_floorPart] = m_floorCurrent;
        m_floorPart = (m_floorPart + 1) % kFloorParts;
        m_floorCurrent = kNoFloor;
    }
}

float BackgroundShaper::noiseFloor() const {
    float floor = m_floorCurrent;
    for (const float minimum : m_floorMin) {
        floor = (std::min)(floor, minimum);
    }
    return floor;
}

void BackgroundShaper::process(const short *voice, const int frames, const int channels, float *game, const float level, const bool headset,
    const bool open) {
    if (game == nullptr || frames <= 0) {
        return;
    }
    // The gate opening again: the sound may be another one now, and what was measured while it closed (the fade-out)
    // is not its floor. The learned voice is kept.
    if (open != m_gameOpen) {
        m_gameOpen = open;
        if (open) {
            restartFloor();
        }
    }
    static const float kVoiceFast = smoothing(0.010);
    static const float kGameFast = smoothing(0.020);
    static const float kAttackFast = smoothing(0.001);
    static const float kGameDecision = smoothing(0.005);
    static const float kGameSlow = smoothing(0.100);
    static const float kRelease50ms = smoothing(0.050);
    static const float kRelease500ms = smoothing(0.500);
    static const float kDuckDown = smoothing(0.020);
    static const float kDuckUp = smoothing(0.300);
    static const float kDuck = fromDb(-kDuckDb);
    static const float kHeadsetFloor = fromDb(-kHeadsetCutDb);
    constexpr int kHold = static_cast<int>(0.2 * kRate);
    constexpr float kFloorBias = 1.5f;               // the minimum sits under the noise's average power
    constexpr float kOverSubtract = 4.0f;           // blade slap and engine ripple count as drone too
    constexpr float kOnsetRatio = 2.5f;             // a shot's crack: the 5 ms level jumps over the 100 ms level
    constexpr int kOnsetHold = static_cast<int>(0.1 * kRate);
    static const float kBassStep = smoothing(1.0 / (kTwoPi * 180.0));
    constexpr int kBlastHold = static_cast<int>(0.16 * kRate);
    static const float kBassAverage = smoothing(1.0);
    // Measured in Arma (vanilla and JSRS): explosions rise 16-22 dB over the bass of the last second, boat engines
    // at idle and at speed 4-12 dB
    constexpr float kBlastOverAverage = 20.0f;       // 13 dB
    // The crack (over 1.2 kHz) tells near from far. 82 mm shells, vanilla and JSRS: 0.039 and 0.069 at 30 m, 0.010 and
    // 0.047 at 300 m, 0.008 and 0.023 at 1 km
    static const float kCrackStep = smoothing(1.0 / (kTwoPi * 1200.0));
    constexpr float kBlastFaint = 0.025f;            // no boost
    constexpr float kBlastLoud = 0.045f;             // all of it
    constexpr float kReleaseHalf = 0.99979f;         // peak envelope halves in about 70 ms

    const float scale = (std::isfinite(level) ? (std::min)((std::max)(level, 0.1f), 1.0f) : 0.5f) / 0.5f;
    const int stride = (std::max)(channels, 1);
    constexpr float kShortScale = 1.0f / 32768.0f;

    VoiceLimits limits = voiceLimits(scale);
    float floor = noiseFloor();

    for (int i = 0; i < frames; ++i) {
        // The talker's voice: speaking now (held a moment), how loud they speak
        const float v = voice != nullptr ? static_cast<float>(voice[static_cast<size_t>(i) * static_cast<size_t>(stride)]) * kShortScale : 0.0f;
        m_voiceFast += (v * v - m_voiceFast) * kVoiceFast;
        if (m_voiceFast > kVoiceGate && m_voiceFast > limits.speakingPower) {
            m_speakingHold = kHold;
        } else if (m_speakingHold > 0) {
            --m_speakingHold;
        }
        m_voiceFrame += v * v;
        m_voicePeakFrame = (std::max)(m_voicePeakFrame, std::fabs(v));

        float x = std::isfinite(game[i]) ? game[i] : 0.0f;
        // Without the deep rumble, which does not go out: a tank's would turn the shots around it down for a noise
        // nobody hears
        m_carriedBass += (x - m_carriedBass) * kBassStep;
        const float overBass = x - m_carriedBass;
        m_carriedBass2 += (overBass - m_carriedBass2) * kBassStep;
        const float carried = overBass - m_carriedBass2;
        m_gamePower += (carried * carried - m_gamePower) * kGameFast;
        // Level for the headset's decision (5 ms): the sound itself goes out kLookahead later, so the headset is
        // already open when a shot's crack arrives
        m_gameEnvelope += (x * x - m_gameEnvelope) * kGameDecision;
        m_gameSlow += (x * x - m_gameSlow) * kGameSlow;

        if (++m_voiceFrameSamples >= kFrame) {
            if (learnVoiceFrame(limits.speakingPower)) {
                limits = voiceLimits(scale);
            }
            m_voiceFrame = 0.0f;
            m_voicePeakFrame = 0.0f;
            m_voiceFrameSamples = 0;
            updateFloor();
            floor = noiseFloor();
        }
        const bool haveFloor = floor < kNoFloor;

        // Steady sound stays under the voice: the whole sound is turned down by what the steady part is over the
        // ceiling (a bang on top of it keeps its punch)
        // Until the floor is known (start of a transmission) all of it counts as steady: an engine would come out at
        // full level for a moment with every press of the button
        const bool settling = open && m_settle > 0 && (m_floorWarmup > 0 || !haveFloor);
        if (m_settle > 0) {
            --m_settle;
        }
        float steadyTarget = 1.0f;
        if (haveFloor || settling) {
            const float steadyRms = std::sqrt(settling ? m_gamePower : kFloorBias * floor);
            if (steadyRms > limits.steadyCeiling) {
                steadyTarget = limits.steadyCeiling / steadyRms;
            }
        }
        m_steadyGain += (steadyTarget - m_steadyGain) * (steadyTarget < m_steadyGain ? (settling ? kGameDecision : kRelease50ms) : kRelease500ms);

        // Headset: noise-cancelling microphone, the drone turned down (sound near the floor, blade slap and engine
        // ripple), sudden sounds (a shot's crack, rising much faster than any slap) kept for a moment
        const bool onset = m_gameEnvelope > kGameGate && m_gameEnvelope > kOnsetRatio * m_gameSlow;
        if (settling) {
            m_onsetHold = 0; // the fade-in is no shot
            m_gameSlow = (std::max)(m_gameSlow, m_gameEnvelope);
        } else if (onset) {
            m_onsetHold = kOnsetHold;
        } else if (m_onsetHold > 0) {
            --m_onsetHold;
        }
        float headsetTarget = 1.0f;
        if (headset && haveFloor && m_onsetHold == 0) {
            const float kept = m_gamePower > kGameGate ? 1.0f - kOverSubtract * kFloorBias * floor / m_gamePower : 0.0f;
            headsetTarget = std::sqrt((std::max)(kept, kHeadsetFloor * kHeadsetFloor));
        }
        if (headset && settling) {
            headsetTarget = kHeadsetFloor;
        }
        m_headsetGain += (headsetTarget - m_headsetGain) * (headsetTarget > m_headsetGain ? kAttackFast : (settling ? kGameDecision : kRelease50ms));

        // Quieter while the talker speaks
        const float duckTarget = m_speakingHold > 0 ? kDuck : 1.0f;
        m_duckGain += (duckTarget - m_duckGain) * (duckTarget < m_duckGain ? kDuckDown : kDuckUp);

        const float delayed = m_lookahead[m_lookaheadPos];
        m_lookahead[m_lookaheadPos] = x;
        m_lookaheadPos = (m_lookaheadPos + 1) % kLookahead;
        // A strong bass onset distinguishes a blast from a short broadband crack.
        // Ignore the initial capture fade-in, which also looks like a sudden onset.
        m_bass += (x - m_bass) * kBassStep;
        m_bassPower += (m_bass * m_bass - m_bassPower) * kGameDecision;
        // Plain average while the sound fades in at the start, so an engine that runs already is known from there on
        m_bassAverage += (m_bassPower - m_bassAverage)
            * (m_blastWarmup > 0 ? 1.0f / static_cast<float>(kWarmupFrames * kFrame + 1 - m_blastWarmup) : kBassAverage);
        m_blastDull += (x - m_blastDull) * kCrackStep;
        const float sharp = x - m_blastDull;
        m_blastDull2 += (sharp - m_blastDull2) * kCrackStep;
        const float crack = sharp - m_blastDull2;
        m_blastPower += (crack * crack - m_blastPower) * kGameDecision;
        m_blastCrack = (std::max)(m_blastPower, m_blastCrack - m_blastCrack * kRelease50ms);
        if (headset) {
            // Drop even a boost already in progress when switching to a headset.
            m_blastHold = 0;
            m_blastMix = 0.0f;
        }
        if (m_blastWarmup > 0) {
            --m_blastWarmup;
        } else if (!headset && open && onset && m_bassPower > 0.0001f && m_bassPower > 0.4f * m_gameEnvelope
            && m_bassPower > kBlastOverAverage * m_bassAverage) {
            if (m_blastHold == 0) {
                m_blastNear = 0.0f;
            }
            m_blastHold = kBlastHold;
        } else if (m_blastHold > 0) {
            --m_blastHold;
        }
        if (m_blastHold > 0) {
            m_blastNear = (std::max)(m_blastNear, (std::min)((std::sqrt(m_blastCrack) - kBlastFaint) / (kBlastLoud - kBlastFaint), 1.0f));
        }
        m_blastMix += m_blastHold > 0 ? (m_blastNear - m_blastMix) * kAttackFast : -m_blastMix * kRelease50ms;
        // Boost the part that survives the radio bandpass. Sub-bass alone would
        // otherwise drive the limiter and leave very little at the listener.
        m_delayedBass += (delayed - m_delayedBass) * kBassStep;
        const float high = delayed - m_delayedBass;
        m_residualBass += (high - m_residualBass) * kBassStep;
        const float attenuation = m_steadyGain * m_headsetGain * m_duckGain;
        const float blast = (high - m_residualBass) * 5.0f * scale;
        x = (delayed + m_blastMix * (blast - delayed)) * attenuation;

        // Lift the usual -6 dB ceiling to +6 dB for blasts, keeping the absolute limit.
        const float ceiling = (std::min)(BackgroundLeveller::kPeak, limits.peakCeiling * (1.0f + 3.0f * m_blastMix));
        m_peakEnvelope = (std::max)(std::fabs(x), m_peakEnvelope * kReleaseHalf);
        if (m_peakEnvelope > ceiling) {
            x *= ceiling / m_peakEnvelope;
        }
        game[i] = std::isfinite(x) ? x : 0.0f;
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
