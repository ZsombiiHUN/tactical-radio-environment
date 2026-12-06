// TRE audio lab: automatic checks for the audio processing, and offline rendering for listening tests.
//
//   tre_audio_lab test                        run the checks (exit code 0 = all passed)
//   tre_audio_lab render <voice.wav> <dir>    render the scenarios from a 48 kHz 16-bit mono voice recording
//
// Uses the same code as the TeamSpeak plugin (ACRE2Core): tre::dsp (AudioDsp.h), computeSpatialCues
// (SpatialCues.h, including the 3D headphone audio), CFilterRadio (old ACRE2 radio sound, for comparison) and CTextMessage (message parsing).

#include "AudioDsp.h"
#include "FilterRadio.h"
#include "SpatialCues.h"
#include "TextMessage.h"

#pragma comment(lib, "xaudio2.lib")

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

using tre::dsp::kSampleRate;
using tre::dsp::kPi;

namespace {

// ------------------------------------------------------------------------------------------ helpers

using Signal = std::vector<float>;

int g_failures = 0;
int g_checks = 0;

void check(const bool condition, const std::string &name, const std::string &detail) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
    }
    std::printf("[%s] %s (%s)\n", condition ? "PASS" : "FAIL", name.c_str(), detail.c_str());
}

std::string fmt(const char *format, double a, double b = 0.0, double c = 0.0, double d = 0.0) {
    char buffer[256];
    std::snprintf(buffer, sizeof(buffer), format, a, b, c, d);
    return buffer;
}

float rms(const float *samples, const size_t count) {
    if (count == 0) {
        return 0.0f;
    }
    double sum = 0.0;
    for (size_t i = 0; i < count; ++i) {
        sum += static_cast<double>(samples[i]) * samples[i];
    }
    return static_cast<float>(std::sqrt(sum / static_cast<double>(count)));
}

float rms(const Signal &s, const size_t from = 0, size_t to = 0) {
    if (to == 0 || to > s.size()) {
        to = s.size();
    }
    return from < to ? rms(s.data() + from, to - from) : 0.0f;
}

float db(const float value) {
    return 20.0f * std::log10(std::max(value, 1e-9f));
}

bool allFinite(const Signal &s) {
    return std::all_of(s.begin(), s.end(), [](const float v) { return std::isfinite(v); });
}

Signal sine(const float frequency, const float amplitude, const float seconds) {
    Signal s(static_cast<size_t>(seconds * kSampleRate));
    for (size_t i = 0; i < s.size(); ++i) {
        s[i] = amplitude * std::sin(2.0f * kPi * frequency * static_cast<float>(i) / kSampleRate);
    }
    return s;
}

// Speech-like test signal: voiced syllables (harmonics of a gliding 110-150 Hz pitch with formant
// weighting) about 4 per second, with pauses. Peak about `peak`. `voiced` marks samples inside syllables.
Signal speechLike(const float seconds, const float peak, std::vector<bool> *voiced = nullptr) {
    const size_t n = static_cast<size_t>(seconds * kSampleRate);
    Signal s(n, 0.0f);
    if (voiced) {
        voiced->assign(n, false);
    }
    const float formants[3] = { 700.0f, 1200.0f, 2600.0f };
    float phase = 0.0f;
    const size_t syllable = static_cast<size_t>(0.18f * kSampleRate);
    const size_t gap = static_cast<size_t>(0.07f * kSampleRate);
    const size_t pause = static_cast<size_t>(0.40f * kSampleRate);
    size_t position = 0;
    int index = 0;
    while (position < n) {
        const size_t start = position;
        const size_t end = std::min(n, start + syllable);
        const float pitchStart = 110.0f + 40.0f * static_cast<float>((index * 7) % 5) / 4.0f;
        for (size_t i = start; i < end; ++i) {
            const float t = static_cast<float>(i - start) / static_cast<float>(syllable);
            const float pitch = pitchStart + 20.0f * t;
            phase += pitch / kSampleRate;
            if (phase >= 1.0f) {
                phase -= 1.0f;
            }
            float value = 0.0f;
            for (int h = 1; h * pitch < 6000.0f; ++h) {
                const float f = h * pitch;
                float weight = 0.0f;
                for (const float formant : formants) {
                    const float distance = (f - formant) / (formant * 0.25f);
                    weight += std::exp(-distance * distance);
                }
                weight += 0.15f / static_cast<float>(h);
                value += weight * std::sin(2.0f * kPi * phase * static_cast<float>(h));
            }
            const float envelope = std::sin(kPi * t); // syllable envelope
            s[i] = value * envelope;
            if (voiced) {
                (*voiced)[i] = t > 0.1f && t < 0.9f;
            }
        }
        ++index;
        position = end + ((index % 4 == 0) ? pause : gap);
    }
    float maximum = 0.0f;
    for (const float v : s) {
        maximum = std::max(maximum, std::fabs(v));
    }
    for (float &v : s) {
        v *= peak / maximum;
    }
    return s;
}

// RMS over the samples where `mask` equals `want`.
float maskedRms(const Signal &s, const std::vector<bool> &mask, const bool want, const size_t skip = 0) {
    double sum = 0.0;
    size_t count = 0;
    for (size_t i = skip; i < s.size() && i < mask.size(); ++i) {
        if (mask[i] == want) {
            sum += static_cast<double>(s[i]) * s[i];
            ++count;
        }
    }
    return count ? static_cast<float>(std::sqrt(sum / static_cast<double>(count))) : 0.0f;
}

// Samples well inside pauses (at least 30 ms from any syllable).
std::vector<bool> quietMask(const std::vector<bool> &voiced) {
    const size_t margin = static_cast<size_t>(0.03f * kSampleRate);
    std::vector<bool> quiet(voiced.size(), false);
    for (size_t i = 0; i < voiced.size(); ++i) {
        bool nearVoice = false;
        const size_t from = i > margin ? i - margin : 0;
        const size_t to = std::min(voiced.size(), i + margin);
        for (size_t j = from; j < to; j += 48) {
            if (voiced[j]) {
                nearVoice = true;
                break;
            }
        }
        quiet[i] = !nearVoice;
    }
    return quiet;
}

Signal highPassed(const Signal &s, const float frequency) {
    tre::dsp::Biquad a, b;
    a.highPass(frequency, 0.5412f);
    b.highPass(frequency, 1.3066f);
    Signal out(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        out[i] = b.process(a.process(s[i]));
    }
    return out;
}

Signal lowPassed(const Signal &s, const float frequency) {
    tre::dsp::Biquad a, b;
    a.lowPass(frequency, 0.5412f);
    b.lowPass(frequency, 1.3066f);
    Signal out(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        out[i] = b.process(a.process(s[i]));
    }
    return out;
}

// Radio processing in 20 ms blocks, like TeamSpeak delivers audio.
Signal radio(const Signal &input, const float quality, const tre::dsp::RadioProfile profile, const bool noise, const bool loudSpeaker = false,
    tre::dsp::RadioVoice *voiceOut = nullptr) {
    tre::dsp::RadioVoice local;
    tre::dsp::RadioVoice &voice = voiceOut ? *voiceOut : local;
    Signal s = input;
    const int block = 960;
    for (size_t start = 0; start < s.size(); start += block) {
        const int count = static_cast<int>(std::min<size_t>(block, s.size() - start));
        voice.process(s.data() + start, count, quality, profile, noise, loudSpeaker);
    }
    return s;
}

// The ACRE2 radio sound through CFilterRadio, with 16-bit samples like the plugin.
Signal legacyRadio(const Signal &input, const float quality, const bool noise, const bool loudSpeaker = false) {
    CFilterRadio filter;
    std::vector<short> pcm(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        pcm[i] = static_cast<short>(std::lround(std::min(1.0f, std::max(-1.0f, input[i])) * 32767.0f));
    }
    const int block = 960;
    for (size_t start = 0; start < pcm.size(); start += block) {
        const int count = static_cast<int>(std::min<size_t>(block, pcm.size() - start));
        filter.process(pcm.data() + start, count, 1, quality, noise, loudSpeaker, false, 0);
    }
    Signal out(pcm.size());
    for (size_t i = 0; i < pcm.size(); ++i) {
        out[i] = static_cast<float>(pcm[i]) / 32768.0f;
    }
    return out;
}

Signal occluded(const Signal &input, const std::function<float(size_t)> &occlusionAt) {
    tre::dsp::OcclusionFilter filter;
    Signal s = input;
    const int block = 960;
    for (size_t start = 0; start < s.size(); start += block) {
        const int count = static_cast<int>(std::min<size_t>(block, s.size() - start));
        filter.process(s.data() + start, count, occlusionAt(start));
    }
    return s;
}

Signal cabined(const Signal &input, const std::function<float(size_t)> &amountAt) {
    tre::dsp::CabinFilter filter;
    Signal s = input;
    const int block = 960;
    for (size_t start = 0; start < s.size(); start += block) {
        const int count = static_cast<int>(std::min<size_t>(block, s.size() - start));
        filter.process(s.data() + start, count, amountAt(start));
    }
    return s;
}

// Mono to stereo: constant-power pan (stand-in for the X3DAudio matrix) then, optionally, SpatialPost.
void spatialize(const Signal &mono, const float lateral, const float cutoff, const bool post, Signal &left, Signal &right) {
    const float angle = (std::min(1.0f, std::max(-1.0f, lateral)) + 1.0f) * 0.25f * kPi;
    const float gainLeft = std::cos(angle);
    const float gainRight = std::sin(angle);
    std::vector<short> pcm(mono.size() * 2);
    for (size_t i = 0; i < mono.size(); ++i) {
        pcm[i * 2] = static_cast<short>(std::lround(std::min(1.0f, std::max(-1.0f, mono[i] * gainLeft)) * 32767.0f));
        pcm[i * 2 + 1] = static_cast<short>(std::lround(std::min(1.0f, std::max(-1.0f, mono[i] * gainRight)) * 32767.0f));
    }
    if (post) {
        tre::dsp::SpatialPost spatial;
        const int block = 960;
        for (size_t start = 0; start < mono.size(); start += block) {
            const int frames = static_cast<int>(std::min<size_t>(block, mono.size() - start));
            spatial.process(pcm.data() + start * 2, frames, 2, cutoff, lateral);
        }
    }
    left.resize(mono.size());
    right.resize(mono.size());
    for (size_t i = 0; i < mono.size(); ++i) {
        left[i] = static_cast<float>(pcm[i * 2]) / 32768.0f;
        right[i] = static_cast<float>(pcm[i * 2 + 1]) / 32768.0f;
    }
}

// Lag (in samples) of b relative to a with the highest correlation, searched in [-maxLag, maxLag].
int bestLag(const Signal &a, const Signal &b, const int maxLag, const size_t from, const size_t to) {
    int best = 0;
    double bestValue = -1e30;
    for (int lag = -maxLag; lag <= maxLag; ++lag) {
        double sum = 0.0;
        for (size_t i = from; i < to; ++i) {
            const long j = static_cast<long>(i) + lag;
            if (j >= 0 && static_cast<size_t>(j) < b.size()) {
                sum += static_cast<double>(a[i]) * b[static_cast<size_t>(j)];
            }
        }
        if (sum > bestValue) {
            bestValue = sum;
            best = lag;
        }
    }
    return best;
}

float maxStep(const Signal &s, const size_t from, const size_t to) {
    float step = 0.0f;
    for (size_t i = std::max<size_t>(from, 1); i < to && i < s.size(); ++i) {
        step = std::max(step, std::fabs(s[i] - s[i - 1]));
    }
    return step;
}

// ------------------------------------------------------------------------------------------- WAV io

bool readWav(const std::string &path, Signal &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    std::vector<char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (data.size() < 44 || std::memcmp(data.data(), "RIFF", 4) != 0 || std::memcmp(data.data() + 8, "WAVE", 4) != 0) {
        return false;
    }
    size_t position = 12;
    int channels = 0, bits = 0, rate = 0;
    while (position + 8 <= data.size()) {
        const std::string id(data.data() + position, 4);
        uint32_t size = 0;
        std::memcpy(&size, data.data() + position + 4, 4);
        const size_t body = position + 8;
        if (body + size > data.size()) {
            size = static_cast<uint32_t>(data.size() - body);
        }
        if (id == "fmt ") {
            uint16_t format = 0, ch = 0, bitsPerSample = 0;
            uint32_t sampleRate = 0;
            std::memcpy(&format, data.data() + body, 2);
            std::memcpy(&ch, data.data() + body + 2, 2);
            std::memcpy(&sampleRate, data.data() + body + 4, 4);
            std::memcpy(&bitsPerSample, data.data() + body + 14, 2);
            if (format != 1) {
                return false;
            }
            channels = ch;
            bits = bitsPerSample;
            rate = static_cast<int>(sampleRate);
        } else if (id == "data") {
            if (channels < 1 || bits != 16 || rate != static_cast<int>(kSampleRate)) {
                std::fprintf(stderr, "need 48000 Hz 16-bit PCM (got %d Hz, %d bit, %d channels)\n", rate, bits, channels);
                return false;
            }
            const size_t frames = size / (2u * static_cast<size_t>(channels));
            out.resize(frames);
            for (size_t i = 0; i < frames; ++i) {
                int16_t sample = 0;
                std::memcpy(&sample, data.data() + body + i * 2u * channels, 2); // first channel
                out[i] = static_cast<float>(sample) / 32768.0f;
            }
            return true;
        }
        position = body + size + (size & 1u);
    }
    return false;
}

bool writeWav(const std::string &path, const std::vector<const Signal *> &channels) {
    const size_t frames = channels.empty() ? 0 : channels[0]->size();
    const uint16_t channelCount = static_cast<uint16_t>(channels.size());
    const uint32_t dataSize = static_cast<uint32_t>(frames * channelCount * 2u);
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    auto put32 = [&file](const uint32_t v) { file.write(reinterpret_cast<const char *>(&v), 4); };
    auto put16 = [&file](const uint16_t v) { file.write(reinterpret_cast<const char *>(&v), 2); };
    file.write("RIFF", 4);
    put32(36u + dataSize);
    file.write("WAVEfmt ", 8);
    put32(16u);
    put16(1u);
    put16(channelCount);
    put32(static_cast<uint32_t>(kSampleRate));
    put32(static_cast<uint32_t>(kSampleRate) * channelCount * 2u);
    put16(static_cast<uint16_t>(channelCount * 2u));
    put16(16u);
    file.write("data", 4);
    put32(dataSize);
    for (size_t i = 0; i < frames; ++i) {
        for (const Signal *channel : channels) {
            const float v = std::min(1.0f, std::max(-1.0f, (*channel)[i]));
            put16(static_cast<uint16_t>(static_cast<int16_t>(std::lround(v * 32767.0f))));
        }
    }
    return static_cast<bool>(file);
}

// --------------------------------------------------------------------------------------------- tests

void testBasics() {
    std::printf("\n-- building blocks\n");
    {
        tre::dsp::Biquad lp;
        lp.lowPass(1000.0f, 0.707f);
        Signal high = sine(8000.0f, 0.5f, 0.5f);
        for (float &v : high) {
            v = lp.process(v);
        }
        const float attenuation = db(rms(high, high.size() / 2) / (0.5f / std::sqrt(2.0f)));
        check(attenuation < -30.0f, "biquad low-pass 1 kHz removes 8 kHz", fmt("%.1f dB", attenuation));
    }
    {
        check(std::fabs(tre::dsp::softClip(0.3f) - 0.3f) < 1e-6f, "soft limiter is linear below 0.5", fmt("softClip(0.3) = %.4f", tre::dsp::softClip(0.3f)));
        float maximum = 0.0f;
        for (int i = -1000; i <= 1000; ++i) {
            maximum = std::max(maximum, std::fabs(tre::dsp::softClip(static_cast<float>(i) * 0.01f)));
        }
        check(maximum <= 1.0f, "soft limiter never exceeds full scale for inputs up to 10x", fmt("max %.4f", maximum));
        float safetyMax = 0.0f;
        for (int i = -1000; i <= 1000; ++i) {
            safetyMax = std::max(safetyMax, std::fabs(tre::dsp::safetyClip(static_cast<float>(i) * 0.01f)));
        }
        check(safetyMax <= 1.0f && tre::dsp::safetyClip(0.8f) == 0.8f, "output safety limiter: untouched below 0.9, never above full scale",
            fmt("max %.4f", safetyMax));
    }
    {
        tre::dsp::Rng rng(42);
        double sum = 0.0;
        float lo = 1.0f, hi = -1.0f;
        for (int i = 0; i < 100000; ++i) {
            const float v = rng.bipolar();
            sum += v;
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        check(std::fabs(sum / 100000.0) < 0.01 && lo >= -1.0f && hi < 1.0f, "random generator is centred and in range",
            fmt("mean %.4f, min %.3f, max %.3f", sum / 100000.0, lo, hi));
    }
}

void testRadioAnalog() {
    std::printf("\n-- analog radio\n");
    using tre::dsp::RadioProfile;
    std::vector<bool> voiced;
    const Signal voice = speechLike(8.0f, 0.3f, &voiced);
    const std::vector<bool> quiet = quietMask(voiced);
    const size_t settle = static_cast<size_t>(0.5f * kSampleRate);

    const Signal clean = radio(voice, 1.0f, RadioProfile::analog, true);
    check(allFinite(clean), "output is finite", "q=1");
    const float cleanQuiet = db(maskedRms(clean, quiet, true, settle));
    check(cleanQuiet < -50.0f, "perfect signal: no hiss in pauses", fmt("%.1f dBFS", cleanQuiet));

    float previous = -200.0f;
    bool increasing = true;
    std::string levels;
    for (const float q : { 0.8f, 0.6f, 0.4f, 0.2f }) {
        const float level = db(maskedRms(radio(voice, q, RadioProfile::analog, true), quiet, true, settle));
        levels += fmt("q=%.1f: %.1f dBFS  ", q, level);
        increasing = increasing && level > previous + 1.0f;
        previous = level;
    }
    check(increasing, "hiss grows as the signal weakens", levels);

    const float weakHiss = db(maskedRms(radio(voice, 0.3f, RadioProfile::analog, true), quiet, true, settle));
    check(weakHiss > -30.0f, "weak signal (q=0.3) has clearly audible hiss", fmt("%.1f dBFS", weakHiss));

    const float noNoise = db(maskedRms(radio(voice, 0.3f, RadioProfile::analog, false), quiet, true, settle));
    check(noNoise < -50.0f, "noise setting off: no hiss even on a weak signal", fmt("%.1f dBFS", noNoise));

    {
        const Signal tenSeconds = speechLike(10.0f, 0.3f);
        tre::dsp::RadioVoice good, weak;
        radio(tenSeconds, 0.6f, RadioProfile::analog, true, false, &good);
        radio(tenSeconds, 0.15f, RadioProfile::analog, true, false, &weak);
        check(good.analogClicks() == 0 && weak.analogClicks() > 10, "threshold clicks only on weak signals",
            fmt("q=0.6: %.0f clicks, q=0.15: %.0f clicks in 10 s", good.analogClicks(), weak.analogClicks()));
    }

    {
        // Fading: level of a steady tone measured every 50 ms
        const Signal tone = sine(1000.0f, 0.2f, 6.0f);
        auto wobble = [&](const float q) {
            const Signal out = radio(tone, q, RadioProfile::analog, false);
            const size_t window = static_cast<size_t>(0.05f * kSampleRate);
            std::vector<float> levels;
            for (size_t start = settle; start + window <= out.size(); start += window) {
                levels.push_back(db(rms(out, start, start + window)));
            }
            double mean = 0.0;
            for (const float l : levels) {
                mean += l;
            }
            mean /= static_cast<double>(levels.size());
            double variance = 0.0;
            for (const float l : levels) {
                variance += (l - mean) * (l - mean);
            }
            return static_cast<float>(std::sqrt(variance / static_cast<double>(levels.size())));
        };
        const float steady = wobble(1.0f);
        const float fading = wobble(0.25f);
        check(steady < 0.5f && fading > 2.0f, "weak signals fade in and out, strong ones are steady",
            fmt("level spread q=1: %.2f dB, q=0.25: %.2f dB", steady, fading));
    }

    {
        const Signal out = radio(voice, 1.0f, RadioProfile::analog, false);
        const float total = rms(out, settle);
        // 8th-order measurement filters so strong in-band speech does not leak into the measurement
        const float high = rms(highPassed(highPassed(out, 6000.0f), 6000.0f), settle);
        const float low = rms(lowPassed(lowPassed(out, 150.0f), 150.0f), settle);
        check(db(high / total) < -40.0f && db(low / total) < -40.0f, "radio audio band is about 300-3000 Hz (and no clipping distortion)",
            fmt("above 6 kHz: %.1f dB, below 150 Hz: %.1f dB", db(high / total), db(low / total)));
    }

    {
        // AGC: a quiet and a loud talker come out at a similar level
        const Signal quietTalker = speechLike(6.0f, 0.05f);
        const Signal loudTalker = speechLike(6.0f, 0.6f);
        const float a = db(rms(radio(quietTalker, 1.0f, RadioProfile::analog, false), settle));
        const float b = db(rms(radio(loudTalker, 1.0f, RadioProfile::analog, false), settle));
        check(std::fabs(a - b) < 6.0f, "microphone AGC evens out quiet and loud talkers (input differs by 21.6 dB)",
            fmt("quiet %.1f dBFS, loud %.1f dBFS", a, b));

        const Signal hot = radio(speechLike(4.0f, 1.0f), 1.0f, RadioProfile::analog, true);
        float peak = 0.0f;
        for (const float v : hot) {
            peak = std::max(peak, std::fabs(v));
        }
        check(peak <= 1.0f && allFinite(hot), "full-scale input stays within full scale", fmt("peak %.3f", peak));
    }

    {
        const float legacyLevel = db(rms(legacyRadio(voice, 1.0f, false), settle));
        const float newLevel = db(rms(clean, settle));
        check(std::fabs(legacyLevel - newLevel) < 4.0f, "loudness close to the ACRE2 radio sound (no volume jump)",
            fmt("ACRE2 %.1f dBFS, TRE %.1f dBFS", legacyLevel, newLevel));
    }

    {
        const Signal headset = radio(voice, 1.0f, RadioProfile::analog, false, false);
        const Signal speaker = radio(voice, 1.0f, RadioProfile::analog, false, true);
        const float headsetLow = db(rms(lowPassed(lowPassed(headset, 400.0f), 400.0f), settle) / rms(headset, settle));
        const float speakerLow = db(rms(lowPassed(lowPassed(speaker, 400.0f), 400.0f), settle) / rms(speaker, settle));
        check(speakerLow < headsetLow - 3.0f, "loudspeaker sounds thinner than the headset",
            fmt("energy below 400 Hz: headset %.1f dB, loudspeaker %.1f dB", headsetLow, speakerLow));
        const float treDrop = db(rms(speaker, settle)) - db(rms(headset, settle));
        const float acreDrop = db(rms(legacyRadio(voice, 1.0f, false, true), settle)) - db(rms(legacyRadio(voice, 1.0f, false, false), settle));
        check(std::fabs(treDrop - acreDrop) < 2.0f, "loudspeaker level relative to the headset matches ACRE2",
            fmt("TRE %.1f dB, ACRE2 %.1f dB", treDrop, acreDrop));
    }
}

void testRadioDigital() {
    std::printf("\n-- digital radio\n");
    using tre::dsp::RadioProfile;
    std::vector<bool> voiced;
    const Signal voice = speechLike(10.0f, 0.3f, &voiced);
    const std::vector<bool> quiet = quietMask(voiced);
    const size_t settle = static_cast<size_t>(0.5f * kSampleRate);

    tre::dsp::RadioVoice perfect;
    const Signal clean = radio(voice, 1.0f, RadioProfile::digital, true, false, &perfect);
    check(allFinite(clean), "output is finite", "q=1");
    check(perfect.digitalErrorFrames() == 0, "perfect signal: no frame errors", fmt("%.0f of %.0f frames", perfect.digitalErrorFrames(), perfect.digitalFrames()));
    const float silence = db(maskedRms(clean, quiet, true, settle));
    check(silence < -60.0f, "digital audio has no hiss in pauses", fmt("%.1f dBFS", silence));

    tre::dsp::RadioVoice fair;
    radio(voice, 0.6f, RadioProfile::digital, true, false, &fair);
    check(fair.digitalErrorFrames() == 0, "fair signal (q=0.6) is still perfectly clean (digital cliff)", fmt("%.0f error frames", fair.digitalErrorFrames()));

    float previous = -1.0f;
    bool increasing = true;
    std::string rates;
    for (const float q : { 0.45f, 0.35f, 0.25f, 0.15f }) {
        tre::dsp::RadioVoice v;
        radio(voice, q, RadioProfile::digital, true, false, &v);
        const float rate = static_cast<float>(v.digitalErrorFrames()) / static_cast<float>(std::max(1, v.digitalFrames()));
        rates += fmt("q=%.2f: %.0f%%  ", q, rate * 100.0f);
        increasing = increasing && rate > previous;
        previous = rate;
    }
    check(increasing, "frame errors rise steeply below the threshold", rates);

    tre::dsp::RadioVoice middle;
    radio(voice, 0.3f, RadioProfile::digital, true, false, &middle);
    check(middle.digitalErrorFrames() > 0 && middle.digitalMutedFrames() > 0 && middle.digitalMutedFrames() < middle.digitalErrorFrames(),
        "weak signal: robotic repeats and short mutes", fmt("%.0f error frames, %.0f muted", middle.digitalErrorFrames(), middle.digitalMutedFrames()));

    tre::dsp::RadioVoice lost;
    const Signal gone = radio(voice, 0.05f, RadioProfile::digital, true, false, &lost);
    const float goneLevel = db(rms(gone, static_cast<size_t>(0.2f * kSampleRate)));
    check(goneLevel < -60.0f, "below the cliff the audio mutes", fmt("%.1f dBFS after the first 200 ms", goneLevel));

    const float analogLevel = db(rms(radio(voice, 1.0f, RadioProfile::analog, false), settle));
    const float digitalLevel = db(rms(clean, settle));
    check(std::fabs(analogLevel - digitalLevel) < 3.0f, "analog and digital have similar loudness",
        fmt("analog %.1f dBFS, digital %.1f dBFS", analogLevel, digitalLevel));

    {
        // Frame transitions are cross-faded: no hard jumps beyond what the audio itself has
        const Signal out = radio(voice, 0.3f, RadioProfile::digital, true);
        const Signal reference = radio(voice, 1.0f, RadioProfile::digital, true);
        const float jumps = maxStep(out, settle, out.size());
        const float normal = maxStep(reference, settle, reference.size());
        check(jumps < normal * 3.0f + 0.05f, "frame errors do not click", fmt("largest step %.3f (clean audio %.3f)", jumps, normal));
    }
}

void testOcclusion() {
    std::printf("\n-- walls\n");
    const size_t settle = static_cast<size_t>(0.2f * kSampleRate);
    bool monotonic = true;
    float previous = 0.0f;
    for (int i = 0; i <= 10; ++i) {
        const float cutoff = tre::dsp::occlusionCutoff(static_cast<float>(i) / 10.0f);
        monotonic = monotonic && cutoff > previous;
        previous = cutoff;
    }
    check(monotonic, "cutoff rises steadily from blocked to clear (the ACRE2 formula turned around below 0.1)",
        fmt("0 -> %.0f Hz, 0.5 -> %.0f Hz, 1 -> %.0f Hz", tre::dsp::occlusionCutoff(0.0f), tre::dsp::occlusionCutoff(0.5f), tre::dsp::occlusionCutoff(1.0f)));

    const Signal voice = speechLike(3.0f, 0.3f);
    const Signal open = occluded(voice, [](size_t) { return 1.0f; });
    bool identical = true;
    for (size_t i = 0; i < voice.size(); ++i) {
        identical = identical && open[i] == voice[i];
    }
    check(identical, "clear line of sight leaves the voice untouched", "occlusion 1");

    auto through = [&](const float frequency, const float occlusion) {
        const Signal tone = sine(frequency, 0.3f, 1.0f);
        const Signal out = occluded(tone, [occlusion](size_t) { return occlusion; });
        return db(rms(out, settle) / rms(tone, settle));
    };
    const float low = through(300.0f, 0.5f);
    const float high = through(4000.0f, 0.5f);
    check(low > -3.0f && high < -12.0f, "one wall (0.5): low voice passes, highs are muffled", fmt("300 Hz %.1f dB, 4 kHz %.1f dB", low, high));
    const float heavy = through(1000.0f, 0.1f);
    check(heavy < -10.0f, "heavy blocking (0.1) muffles even 1 kHz", fmt("%.1f dB", heavy));

    const Signal tone = sine(200.0f, 0.5f, 2.0f);
    const size_t change = tone.size() / 2;
    const Signal switched = occluded(tone, [change](size_t at) { return at < change ? 1.0f : 0.2f; });
    const float step = maxStep(switched, 1, switched.size());
    check(step < 0.05f && allFinite(switched), "a sudden wall change does not click", fmt("largest step %.4f", step));
}

void testCabin() {
    std::printf("\n-- vehicle cabin\n");
    const size_t settle = static_cast<size_t>(0.2f * kSampleRate);
    const Signal voice = speechLike(3.0f, 0.3f);
    const Signal open = cabined(voice, [](size_t) { return 0.0f; });
    bool identical = true;
    for (size_t i = 0; i < voice.size(); ++i) {
        identical = identical && open[i] == voice[i];
    }
    check(identical, "no closed vehicle in between leaves the voice untouched", "cabin 0");

    auto through = [&](const float frequency, const float amount) {
        const Signal tone = sine(frequency, 0.3f, 1.0f);
        const Signal out = cabined(tone, [amount](size_t) { return amount; });
        return db(rms(out, settle) / rms(tone, settle));
    };
    const float low = through(380.0f, 0.5f);
    const float high = through(6000.0f, 0.5f);
    check(low > -1.0f && high < -20.0f, "car (0.5): low voice passes (boxy), highs drop steeply",
        fmt("380 Hz %+.1f dB, 6 kHz %.1f dB", low, high));
    const float carMid = through(3000.0f, 0.5f);
    const float tankMid = through(3000.0f, 0.6f);
    const float maxMid = through(3000.0f, 1.0f);
    check(tankMid < carMid - 1.0f && maxMid < tankMid - 3.0f, "heavier vehicles sound more muffled",
        fmt("3 kHz: car %.1f dB, tank %.1f dB, maximum %.1f dB", carMid, tankMid, maxMid));
    const float ring = through(1300.0f, 0.6f);
    const float beside = through(1700.0f, 0.6f);
    check(ring > beside + 3.0f, "panels ring a little (resonance around 1.3 kHz)", fmt("1300 Hz %+.1f dB, 1700 Hz %+.1f dB", ring, beside));

    // Different from a wall with the same loss in the highs: a wall only low-passes
    const Signal tone380 = sine(380.0f, 0.3f, 1.0f);
    const float wallLow = db(rms(occluded(tone380, [](size_t) { return 0.35f; }), settle) / rms(tone380, settle));
    check(low > wallLow + 2.0f, "sounds different from a wall: the cabin's low mids are boosted, a wall's are not",
        fmt("380 Hz: cabin %+.1f dB, wall %+.1f dB", low, wallLow));

    bool notLouder = true;
    std::string levels;
    for (const float amount : { 0.25f, 0.5f, 0.6f, 1.0f }) {
        const float change = db(rms(cabined(voice, [amount](size_t) { return amount; }), settle) / rms(voice, settle));
        notLouder = notLouder && change < 0.5f;
        levels += fmt("%.2f: %+.1f dB  ", amount, change);
    }
    check(notLouder, "the cabin sound never makes the voice louder", levels);

    const Signal tone = sine(200.0f, 0.5f, 2.0f);
    const size_t change = tone.size() / 2;
    const Signal closing = cabined(tone, [change](size_t at) { return at < change ? 0.0f : 0.6f; });
    const Signal opening = cabined(tone, [change](size_t at) { return at < change ? 0.6f : 0.0f; });
    const float step = std::max(maxStep(closing, 1, closing.size()), maxStep(opening, 1, opening.size()));
    check(step < 0.05f && allFinite(closing) && allFinite(opening), "getting in or out does not click", fmt("largest step %.4f", step));
}

void testSpatial() {
    std::printf("\n-- direction and distance\n");
    const float side = tre::dsp::interauralDelay(1.0f);
    check(std::fabs(side - 0.000656f) < 0.00003f && tre::dsp::interauralDelay(0.0f) == 0.0f && std::fabs(tre::dsp::interauralDelay(-1.0f) + side) < 1e-7f,
        "interaural delay: 0 in front, about 0.66 ms at the side", fmt("%.0f us", side * 1e6f));

    check(tre::dsp::spatialCutoff(2.0f, 1.0f, 1.0f) >= 15500.0f, "close, face to face: no filtering", fmt("%.0f Hz", tre::dsp::spatialCutoff(2.0f, 1.0f, 1.0f)));
    check(tre::dsp::spatialCutoff(5.0f, -1.0f, 1.0f) <= 3500.0f, "talker facing away: duller", fmt("%.0f Hz", tre::dsp::spatialCutoff(5.0f, -1.0f, 1.0f)));
    check(tre::dsp::spatialCutoff(5.0f, 1.0f, -1.0f) <= 7500.0f, "voice behind the listener: slightly duller", fmt("%.0f Hz", tre::dsp::spatialCutoff(5.0f, 1.0f, -1.0f)));
    const float farCutoff = tre::dsp::spatialCutoff(100.0f, 1.0f, 1.0f);
    check(farCutoff > 4000.0f && farCutoff < 6000.0f, "100 m away: highs absorbed by air", fmt("%.0f Hz", farCutoff));

    // Cues from positions (X3DAudio coordinates: x east, y up, z north). Listener at origin facing north.
    const X3DAUDIO_VECTOR origin{0.0f, 0.0f, 0.0f};
    const X3DAUDIO_VECTOR north{0.0f, 0.0f, 1.0f};
    const SpatialCues east = computeSpatialCues(origin, north, X3DAUDIO_VECTOR{10.0f, 0.0f, 0.0f}, X3DAUDIO_VECTOR{-1.0f, 0.0f, 0.0f}, true);
    check(std::fabs(east.lateral - 1.0f) < 0.01f && std::fabs(east.talkerFacing - 1.0f) < 0.01f && std::fabs(east.listenerFacing) < 0.01f && std::fabs(east.distance - 10.0f) < 0.01f,
        "talker 10 m to the east, facing us: fully right", fmt("lateral %.2f, talker %.2f, listener %.2f", east.lateral, east.talkerFacing, east.listenerFacing));
    const SpatialCues away = computeSpatialCues(origin, north, X3DAUDIO_VECTOR{0.0f, 0.0f, 10.0f}, north, true);
    check(away.talkerFacing < -0.99f && away.listenerFacing > 0.99f && std::fabs(away.lateral) < 0.01f, "talker ahead, facing away",
        fmt("talker %.2f, listener %.2f", away.talkerFacing, away.listenerFacing, 0.0));
    const SpatialCues behind = computeSpatialCues(origin, north, X3DAUDIO_VECTOR{0.0f, 0.0f, -10.0f}, north, true);
    check(behind.listenerFacing < -0.99f && behind.talkerFacing > 0.99f, "talker behind us, facing our back", fmt("listener %.2f, talker %.2f", behind.listenerFacing, behind.talkerFacing));
    const SpatialCues west = computeSpatialCues(origin, north, X3DAUDIO_VECTOR{-10.0f, 0.0f, 0.0f}, X3DAUDIO_VECTOR{1.0f, 0.0f, 0.0f}, false);
    check(west.lateral < -0.99f && west.talkerFacing == 1.0f, "loudspeaker to the west: fully left, no directivity", fmt("lateral %.2f", west.lateral));

    // Interaural delay applied to the far ear (same signal on both channels, source fully right)
    const Signal voice = speechLike(2.0f, 0.3f);
    std::vector<short> both(voice.size() * 2);
    for (size_t i = 0; i < voice.size(); ++i) {
        both[i * 2] = both[i * 2 + 1] = static_cast<short>(std::lround(voice[i] * 32767.0f));
    }
    tre::dsp::SpatialPost itd;
    for (size_t start = 0; start < voice.size(); start += 960) {
        itd.process(both.data() + start * 2, static_cast<int>(std::min<size_t>(960, voice.size() - start)), 2, 20000.0f, 1.0f);
    }
    Signal left(voice.size()), right(voice.size());
    for (size_t i = 0; i < voice.size(); ++i) {
        left[i] = static_cast<float>(both[i * 2]) / 32768.0f;
        right[i] = static_cast<float>(both[i * 2 + 1]) / 32768.0f;
    }
    const size_t from = static_cast<size_t>(0.5f * kSampleRate);
    const int lag = bestLag(right, left, 48, from, voice.size() - 64);
    const int expected = static_cast<int>(std::lround(side * kSampleRate));
    check(std::abs(lag - expected) <= 1, "source on the right reaches the left ear later", fmt("left lags by %.0f samples (expected %.0f)", lag, expected));
    float difference = 0.0f;
    for (size_t i = 0; i < voice.size(); ++i) {
        difference = std::max(difference, std::fabs(right[i] - std::lround(voice[i] * 32767.0f) / 32768.0f));
    }
    check(difference < 0.0002f, "near ear is not delayed", fmt("max difference %.5f", difference));

    // Moving source: the delay glides without clicks
    std::vector<short> pcm(static_cast<size_t>(2.0f * kSampleRate) * 2);
    const Signal tone = sine(300.0f, 0.4f, 2.0f);
    for (size_t i = 0; i < tone.size(); ++i) {
        pcm[i * 2] = pcm[i * 2 + 1] = static_cast<short>(tone[i] * 32767.0f);
    }
    tre::dsp::SpatialPost post;
    for (size_t start = 0; start < tone.size(); start += 960) {
        const float lateral = start < tone.size() / 2 ? -1.0f : 1.0f; // jumps from left to right
        post.process(pcm.data() + start * 2, static_cast<int>(std::min<size_t>(960, tone.size() - start)), 2, 20000.0f, lateral);
    }
    Signal moved(tone.size());
    for (size_t i = 0; i < tone.size(); ++i) {
        moved[i] = static_cast<float>(pcm[i * 2]) / 32768.0f;
    }
    const float step = maxStep(moved, 1, moved.size());
    check(step < 0.03f, "source jumping sides does not click", fmt("largest step %.4f", step));
}

// ------------------------------------------------------------------------------- 3D headphone audio

using tre::dsp::HeadVector;

HeadVector headDirection(const float azimuthDegrees, const float elevationDegrees) {
    // azimuth clockwise from the front (90 = right), elevation up
    const float az = azimuthDegrees * kPi / 180.0f;
    const float el = elevationDegrees * kPi / 180.0f;
    return HeadVector{ std::cos(el) * std::sin(az), std::sin(el), std::cos(el) * std::cos(az) };
}

Signal whiteNoise(const float seconds, const float amplitude, const uint32_t seed) {
    tre::dsp::Rng rng(seed);
    Signal s(static_cast<size_t>(seconds * kSampleRate));
    for (float &v : s) {
        v = amplitude * rng.bipolar();
    }
    return s;
}

using tre::dsp::kBinauralLevel;

// Renders like the plugin: 10 ms callbacks, the game updates direction and distance every 60 ms.
// Optionally sends to a room and adds its output.
void binauralRender(const Signal &mono, const std::function<HeadVector(size_t)> &directionAt, const std::function<float(size_t)> &distanceAt,
    Signal &left, Signal &right, const float gain = 1.0f, const float cutoff = 20000.0f, tre::dsp::Room *room = nullptr,
    tre::dsp::Binaural *state = nullptr) {
    tre::dsp::Binaural local;
    tre::dsp::Binaural &voice = state ? *state : local;
    left.assign(mono.size(), 0.0f);
    right.assign(mono.size(), 0.0f);
    const size_t callback = 480;
    const size_t update = 2880;
    Signal roomLeft(callback), roomRight(callback);
    for (size_t start = 0; start < mono.size(); start += callback) {
        const int frames = static_cast<int>(std::min(callback, mono.size() - start));
        const size_t updated = start - start % update;
        voice.process(mono.data() + start, left.data() + start, right.data() + start, frames, directionAt(updated), distanceAt(updated), gain, cutoff);
        if (room) {
            room->begin(frames);
            room->send(mono.data() + start, frames, std::sqrt(gain));
            if (room->process(roomLeft.data(), roomRight.data(), frames)) {
                for (int f = 0; f < frames; ++f) {
                    left[start + f] += roomLeft[f];
                    right[start + f] += roomRight[f];
                }
            }
        }
    }
}

Signal bandPassed(const Signal &s, const float low, const float high) {
    return lowPassed(highPassed(s, low), high);
}

void testBinaural() {
    std::printf("\n-- 3D headphone audio (HRTF)\n");
    using namespace tre::dsp;
    {
        bool finite = true;
        float weakest = 1e9f;
        for (int i = 0; i < hrtf::kAzimuthSteps * hrtf::kElevationSteps; ++i) {
            double energy = 0.0;
            for (int t = 0; t < hrtf::kTaps; ++t) {
                const float v = hrtf::kFilters[static_cast<size_t>(i) * hrtf::kTaps + t] * hrtf::kFilterScale;
                finite = finite && std::isfinite(v);
                energy += static_cast<double>(v) * v;
            }
            finite = finite && std::isfinite(hrtf::kItd[i]);
            weakest = std::min(weakest, static_cast<float>(energy));
        }
        check(finite && weakest > 1e-4f, "HRTF table: every direction has a finite, audible filter", fmt("weakest filter energy %.4f", weakest));
    }

    const float itdRight = hrtfItd(headDirection(90.0f, 0.0f));
    const float itdLeft = hrtfItd(headDirection(-90.0f, 0.0f));
    const float itdFront = hrtfItd(headDirection(0.0f, 0.0f));
    const float itdBack = hrtfItd(headDirection(180.0f, 0.0f));
    check(itdRight > 0.00055f && itdRight < 0.0008f && std::fabs(itdLeft + itdRight) < 1e-6f && std::fabs(itdFront) < 0.00003f && std::fabs(itdBack) < 0.00003f,
        "stored interaural delay: 0 in front and behind, largest at the side, symmetric",
        fmt("right %.0f us, left %.0f us, front %.0f us, back %.0f us", itdRight * 1e6f, itdLeft * 1e6f, itdFront * 1e6f, itdBack * 1e6f));

    const Signal noise = whiteNoise(2.0f, 0.2f, 1234u);
    const size_t settle = static_cast<size_t>(0.1f * kSampleRate);
    auto fixed = [](const HeadVector d) { return [d](size_t) { return d; }; };
    auto at = [](const float metres) { return [metres](size_t) { return metres; }; };
    Signal rl, rr;
    binauralRender(noise, fixed(headDirection(90.0f, 0.0f)), at(5.0f), rl, rr);
    {
        const float low = db(rms(bandPassed(rr, 80.0f, 250.0f), settle) / rms(bandPassed(rl, 80.0f, 250.0f), settle));
        const float mid = db(rms(bandPassed(rr, 500.0f, 4000.0f), settle) / rms(bandPassed(rl, 500.0f, 4000.0f), settle));
        const float high = db(rms(bandPassed(rr, 4000.0f, 10000.0f), settle) / rms(bandPassed(rl, 4000.0f, 10000.0f), settle));
        check(low < 4.0f && mid > 6.0f && high > 10.0f, "source on the right: head shadow grows with frequency (lows reach both ears)",
            fmt("right ear louder by %.1f dB (80-250 Hz), %.1f dB (0.5-4 kHz), %.1f dB (4-10 kHz)", low, mid, high));
        const Signal lowLeft = lowPassed(rl, 1500.0f);
        const Signal lowRight = lowPassed(rr, 1500.0f);
        const int lag = bestLag(lowRight, lowLeft, 60, settle, rl.size() - 64);
        // Filters and delay together: the KU100's measured low-frequency ITD at the side is about 0.74 ms.
        check(lag >= 32 && lag <= 39, "source on the right reaches the left ear about 0.7 ms later", fmt("left lags by %.0f samples (%.0f us)", lag, lag * 1e6 / kSampleRate));
    }
    {
        Signal ll, lr;
        binauralRender(noise, fixed(headDirection(-90.0f, 0.0f)), at(5.0f), ll, lr);
        float difference = 0.0f;
        for (size_t i = 0; i < noise.size(); ++i) {
            difference = std::max(difference, std::max(std::fabs(ll[i] - rr[i]), std::fabs(lr[i] - rl[i])));
        }
        check(difference < 1e-4f, "left and right are mirror images", fmt("max difference %.6f", difference));
    }
    {
        Signal fl, fr, bl, br, ul, ur, dl, dr;
        binauralRender(noise, fixed(headDirection(30.0f, 0.0f)), at(5.0f), fl, fr);
        binauralRender(noise, fixed(headDirection(150.0f, 0.0f)), at(5.0f), bl, br);
        const float lowDiff = std::fabs(db(rms(bandPassed(fr, 100.0f, 500.0f), settle) / rms(bandPassed(br, 100.0f, 500.0f), settle)));
        const float highDiff = db(rms(bandPassed(fr, 2000.0f, 8000.0f), settle) / rms(bandPassed(br, 2000.0f, 8000.0f), settle));
        check(lowDiff < 2.0f && highDiff > 2.0f, "front and back sound different (same left/right cues, pinna cue in the highs)",
            fmt("30 deg front vs 150 deg back: %.1f dB (0.1-0.5 kHz), front brighter by %.1f dB (2-8 kHz)", lowDiff, highDiff));
        // Above and below: the pinna notches move. Mean difference of the spectra in third-octave bands, 2-14 kHz.
        auto bands = [](const HeadVector &direction) {
            std::array<float, hrtf::kTaps> filter{};
            hrtfLeftEar(direction, filter.data());
            std::vector<float> levels;
            for (float centre = 2000.0f; centre <= 14000.0f; centre *= 1.26f) {
                double power = 0.0;
                for (float f = centre / 1.12f; f < centre * 1.12f; f += 50.0f) {
                    double re = 0.0, im = 0.0;
                    for (int t = 0; t < hrtf::kTaps; ++t) {
                        re += filter[t] * std::cos(2.0 * kPi * f * t / kSampleRate);
                        im -= filter[t] * std::sin(2.0 * kPi * f * t / kSampleRate);
                    }
                    power += re * re + im * im;
                }
                levels.push_back(10.0f * std::log10(static_cast<float>(power) + 1e-12f));
            }
            return levels;
        };
        auto spectralDistance = [](const std::vector<float> &a, const std::vector<float> &b) {
            float sum = 0.0f;
            for (size_t i = 0; i < a.size(); ++i) {
                sum += std::fabs(a[i] - b[i]);
            }
            return sum / static_cast<float>(a.size());
        };
        const float upDown = spectralDistance(bands(headDirection(0.0f, 45.0f)), bands(headDirection(0.0f, -45.0f)));
        const float neighbour = spectralDistance(bands(headDirection(0.0f, 0.0f)), bands(headDirection(0.0f, 10.0f)));
        // The measured KU100 data has 3.5 dB between 45 degrees up and down (left ear, same measure); baking
        // (minimum phase, left/right symmetry, grid) must keep most of it.
        check(upDown > 2.8f && upDown > 2.0f * neighbour, "above and below sound different (keeps the measured elevation cues)",
            fmt("45 deg up vs 45 deg down: %.1f dB average difference at 2-14 kHz (measured data 3.5 dB; 10 deg apart: %.1f dB)", upDown, neighbour));
    }
    {
        // Loudness compared with the panning it replaces: X3DAudio pans by amplitude (left + right = distance gain).
        const Signal voice = speechLike(2.0f, 0.3f);
        double sumDifference = 0.0;
        float worst = 0.0f;
        int count = 0;
        float frontDifference = 0.0f;
        for (int azimuth = 0; azimuth < 360; azimuth += 30) {
            Signal l, r;
            binauralRender(voice, fixed(headDirection(static_cast<float>(azimuth), 0.0f)), at(5.0f), l, r, kBinauralLevel);
            const float binauralPower = rms(l, settle) * rms(l, settle) + rms(r, settle) * rms(r, settle);
            const float side = std::sin(static_cast<float>(azimuth) * kPi / 180.0f);
            const float pannedPower = rms(voice, settle) * rms(voice, settle) * 0.5f * (1.0f + side * side); // ((1-s)/2)^2 + ((1+s)/2)^2
            const float difference = 10.0f * std::log10(binauralPower / pannedPower);
            sumDifference += difference;
            worst = std::max(worst, std::fabs(difference));
            if (azimuth == 0) {
                frontDifference = difference;
            }
            ++count;
        }
        const float average = static_cast<float>(sumDifference / count);
        check(std::fabs(average) < 1.0f && std::fabs(frontDifference) < 3.0f && worst < 5.0f, "loudness matches the panned voice (no volume jump)",
            fmt("average %.1f dB, in front %.1f dB, largest %.1f dB around the horizon", average, frontDifference, worst));
    }
    {
        Signal nl, nr, fl, fr;
        binauralRender(noise, fixed(headDirection(90.0f, 0.0f)), at(0.2f), nl, nr);
        binauralRender(noise, fixed(headDirection(90.0f, 0.0f)), at(3.0f), fl, fr);
        const float nearIld = db(rms(nr, settle) / rms(nl, settle));
        const float farIld = db(rms(fr, settle) / rms(fl, settle));
        check(nearIld > farIld + 3.0f, "a voice right next to one ear is much louder in that ear", fmt("20 cm: %.1f dB, 3 m: %.1f dB between the ears", nearIld, farIld));
    }
    {
        // Head turning: the direction jumps every 60 ms (like the game's updates), a full turn in 0.6 s.
        const Signal tone = sine(500.0f, 0.4f, 2.0f);
        Signal sl, sr, ml, mr, jl, jr;
        binauralRender(tone, fixed(headDirection(0.0f, 0.0f)), at(2.0f), sl, sr);
        binauralRender(tone, [](size_t i) { return headDirection(600.0f * static_cast<float>(i) / kSampleRate, 0.0f); }, at(2.0f), ml, mr);
        binauralRender(tone, [&tone](size_t i) { return headDirection(i < tone.size() / 2 ? 0.0f : 180.0f, 0.0f); }, at(2.0f), jl, jr);
        // A click is broadband: look above 4 kHz, where a 500 Hz tone has nothing, relative to the tone's peak.
        auto clicks = [settle](const Signal &a, const Signal &b) {
            float peak = 0.0f, high = 0.0f;
            const Signal ha = highPassed(highPassed(a, 4000.0f), 4000.0f);
            const Signal hb = highPassed(highPassed(b, 4000.0f), 4000.0f);
            for (size_t i = settle; i < a.size(); ++i) {
                peak = std::max(peak, std::max(std::fabs(a[i]), std::fabs(b[i])));
                high = std::max(high, std::max(std::fabs(ha[i]), std::fabs(hb[i])));
            }
            return db(high / peak);
        };
        const float steady = clicks(sl, sr);
        const float turning = clicks(ml, mr);
        const float jump = clicks(jl, jr);
        check(turning < -50.0f && jump < -50.0f, "turning the head and sudden direction changes do not click",
            fmt("energy above 4 kHz: still %.0f dB, turning %.0f dB, front-to-back jump %.0f dB", steady, turning, jump));
        // The jump must actually arrive behind the listener: once settled, broadband output matches a voice that was
        // always behind, and not one that stayed in front.
        const Signal noise = whiteNoise(2.0f, 0.2f, 4321u);
        Signal tl, tr, bl, br, fl, fr;
        binauralRender(noise, [&noise](size_t i) { return headDirection(i < noise.size() / 2 ? 0.0f : 180.0f, 0.0f); }, at(2.0f), tl, tr);
        binauralRender(noise, fixed(headDirection(180.0f, 0.0f)), at(2.0f), bl, br);
        binauralRender(noise, fixed(headDirection(0.0f, 0.0f)), at(2.0f), fl, fr);
        auto difference = [&noise](const Signal &a, const Signal &b, const Signal &c, const Signal &d) {
            double error = 0.0, energy = 0.0;
            for (size_t i = noise.size() * 3 / 4; i < noise.size(); ++i) {
                error += (static_cast<double>(a[i]) - c[i]) * (a[i] - c[i]) + (static_cast<double>(b[i]) - d[i]) * (b[i] - d[i]);
                energy += static_cast<double>(c[i]) * c[i] + static_cast<double>(d[i]) * d[i];
            }
            return static_cast<float>(10.0 * std::log10(error / (energy + 1e-30) + 1e-30));
        };
        const float toBehind = difference(tl, tr, bl, br);
        const float toFront = difference(tl, tr, fl, fr);
        check(toBehind < -40.0f && toFront > -15.0f, "a voice that jumps from in front to behind gets there",
            fmt("difference to a voice behind %.0f dB, to a voice in front %.0f dB", toBehind, toFront));
    }
    {
        // Gain glides between the game's updates.
        const Signal tone = sine(300.0f, 0.4f, 1.0f);
        tre::dsp::Binaural voice;
        Signal l(tone.size()), r(tone.size());
        for (size_t start = 0; start < tone.size(); start += 480) {
            const float gain = start < tone.size() / 2 ? 1.0f : 0.1f;
            voice.process(tone.data() + start, l.data() + start, r.data() + start, static_cast<int>(std::min<size_t>(480, tone.size() - start)),
                headDirection(0.0f, 0.0f), 3.0f, gain, 20000.0f);
        }
        Signal reference(tone.size()), unused(tone.size());
        tre::dsp::Binaural still;
        still.process(tone.data(), reference.data(), unused.data(), static_cast<int>(tone.size()), headDirection(0.0f, 0.0f), 3.0f, 1.0f, 20000.0f);
        const float step = maxStep(l, settle, l.size());
        const float normal = maxStep(reference, settle, reference.size());
        check(step <= normal * 1.05f, "a sudden volume change glides (no click)", fmt("largest step %.4f (steady %.4f)", step, normal));
        const float settled = db(rms(l, tone.size() * 3 / 4) / rms(reference, tone.size() * 3 / 4));
        check(std::fabs(settled + 20.0f) < 0.5f, "a volume change reaches its new level", fmt("%.2f dB (intended -20 dB)", settled));
    }
    {
        // CPU cost: 32 voices talking at once.
        const Signal voice = speechLike(1.0f, 0.3f);
        std::vector<tre::dsp::Binaural> voices(32);
        Signal l(480), r(480);
        // Thread CPU time, so a busy machine pausing this test does not count.
        auto cpuSeconds = []() {
            FILETIME created, exited, kernel, user;
            GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user);
            const auto value = [](const FILETIME &t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
            return static_cast<double>(value(kernel) + value(user)) * 1e-7;
        };
        const double begin = cpuSeconds();
        for (size_t start = 0; start + 480 <= voice.size(); start += 480) {
            for (size_t v = 0; v < voices.size(); ++v) {
                const float azimuth = static_cast<float>(v) * 11.0f + 300.0f * static_cast<float>(start) / kSampleRate;
                voices[v].process(voice.data() + start, l.data(), r.data(), 480, headDirection(azimuth, 0.0f), 4.0f, 1.0f, 12000.0f);
            }
        }
        const double seconds = cpuSeconds() - begin;
        check(seconds < 0.5, "32 moving voices at once run easily in real time", fmt("%.1f %% of one CPU core", seconds * 100.0));
    }
}

void testRoom() {
    std::printf("\n-- room sound\n");
    using tre::dsp::Room;
    const size_t callback = 480;
    // Impulse response
    auto impulse = [&](const float enclosure, const float size, Signal &left, Signal &right, float &rt60) {
        Room room;
        room.setEnvironment(enclosure, size);
        room.reset(); // start at the target surroundings
        const size_t length = static_cast<size_t>(3.0f * kSampleRate);
        left.assign(length, 0.0f);
        right.assign(length, 0.0f);
        Signal pulse(callback, 0.0f);
        pulse[0] = 1.0f;
        for (size_t start = 0; start < length; start += callback) {
            room.begin(static_cast<int>(callback));
            if (start == 0) {
                room.send(pulse.data(), static_cast<int>(callback), 1.0f);
            }
            room.process(left.data() + start, right.data() + start, static_cast<int>(callback));
        }
        rt60 = room.rt60();
    };
    Signal left, right;
    float target = 0.0f;
    impulse(1.0f, 8.0f, left, right, target);
    // Decay rate from the energy envelope between -5 and -25 dB (Schroeder integration), extrapolated to 60 dB.
    std::vector<double> schroeder(left.size());
    double total = 0.0;
    for (size_t i = left.size(); i-- > 0;) {
        total += static_cast<double>(left[i]) * left[i] + static_cast<double>(right[i]) * right[i];
        schroeder[i] = total;
    }
    size_t t5 = 0, t25 = 0;
    for (size_t i = 0; i < schroeder.size(); ++i) {
        const double level = 10.0 * std::log10(schroeder[i] / schroeder[0] + 1e-30);
        if (t5 == 0 && level <= -5.0) {
            t5 = i;
        }
        if (t25 == 0 && level <= -25.0) {
            t25 = i;
            break;
        }
    }
    const float measured = t25 > t5 ? 3.0f * static_cast<float>(t25 - t5) / kSampleRate : 0.0f;
    check(measured > target * 0.65f && measured < target * 1.35f, "room tail decays at the intended rate", fmt("RT60 %.2f s (intended %.2f s)", measured, target));
    double lr = 0.0, ll = 0.0, rr = 0.0;
    for (size_t i = 0; i < left.size(); ++i) {
        lr += static_cast<double>(left[i]) * right[i];
        ll += static_cast<double>(left[i]) * left[i];
        rr += static_cast<double>(right[i]) * right[i];
    }
    const float correlation = static_cast<float>(lr / std::sqrt(ll * rr + 1e-30));
    check(ll > 1e-6 && rr > 1e-6 && std::fabs(correlation) < 0.5f && allFinite(left) && allFinite(right), "room sound is different in each ear (wide, not in the head)",
        fmt("left/right correlation %.2f", correlation));

    // How loud the room is next to the voice itself
    const Signal voice = speechLike(3.0f, 0.3f);
    auto wetRatio = [&](const float enclosure, const float size) {
        Room room;
        room.setEnvironment(enclosure, size);
        room.reset();
        Signal l(voice.size(), 0.0f), r(voice.size(), 0.0f);
        for (size_t start = 0; start < voice.size(); start += callback) {
            const int frames = static_cast<int>(std::min(callback, voice.size() - start));
            room.begin(frames);
            room.send(voice.data() + start, frames, 1.0f);
            room.process(l.data() + start, r.data() + start, frames);
        }
        const float wet = std::sqrt(0.5f * (rms(l, callback * 10) * rms(l, callback * 10) + rms(r, callback * 10) * rms(r, callback * 10)));
        return db(wet / (rms(voice, callback * 10) * 0.7071f)); // per ear: the panned voice has half its power in each ear
    };
    const float indoor = wetRatio(1.0f, 6.0f);
    const float street = wetRatio(0.3f, 25.0f);
    const float field = wetRatio(0.0f, 60.0f);
    check(indoor > -14.0f && indoor < -5.0f && field < -20.0f && field > -34.0f && street > field && street < indoor,
        "room level: clear indoors, faint outdoors", fmt("room %.1f dB, street %.1f dB, open field %.1f dB below the voice", -indoor, -street, -field));

    // Idle: after the tail nothing more is processed
    {
        Room room;
        room.setEnvironment(1.0f, 10.0f);
        room.reset();
        Signal l(callback), r(callback);
        room.begin(static_cast<int>(callback));
        room.send(voice.data(), static_cast<int>(callback), 1.0f);
        room.process(l.data(), r.data(), static_cast<int>(callback));
        int active = 0;
        for (int i = 0; i < 1000; ++i) {
            room.begin(static_cast<int>(callback));
            if (room.process(l.data(), r.data(), static_cast<int>(callback))) {
                ++active;
            }
        }
        const float activeSeconds = static_cast<float>(active) * callback / kSampleRate;
        check(activeSeconds < room.rt60() + 0.4f, "room stops working once its tail has died away", fmt("%.2f s after the last voice (RT60 %.2f s)", activeSeconds, room.rt60()));
    }
    {
        // Walking indoors in silence: the first voice inside already gets the indoor room.
        Room room;
        room.setEnvironment(0.0f, 60.0f);
        room.reset();
        room.setEnvironment(1.0f, 8.0f);
        Signal l(callback), r(callback);
        for (int i = 0; i < 300; ++i) { // 3 s without any voice
            room.begin(static_cast<int>(callback));
            room.process(l.data(), r.data(), static_cast<int>(callback));
        }
        Room inside;
        inside.setEnvironment(1.0f, 8.0f);
        inside.reset();
        check(std::fabs(room.wetLevel() - inside.wetLevel()) < 0.01f, "the room follows the surroundings while nobody talks",
            fmt("echo level %.3f after 3 s of silence (indoors %.3f)", room.wetLevel(), inside.wetLevel()));
    }
}

void testX3DAudioPower() {
    std::printf("\n-- X3DAudio distance gain\n");
    X3DAUDIO_HANDLE instance;
    X3DAudioInitialize(SPEAKER_STEREO, X3DAUDIO_SPEED_OF_SOUND, instance);
    float worst = 0.0f;
    for (const float distance : { 0.5f, 1.0f, 2.5f, 5.0f, 20.0f }) {
        float lowest = 1e9f, highest = 0.0f;
        for (int azimuth = 0; azimuth < 360; azimuth += 15) {
            X3DAUDIO_LISTENER listener = {};
            listener.OrientFront = X3DAUDIO_VECTOR(0.0f, 0.0f, 1.0f);
            listener.OrientTop = X3DAUDIO_VECTOR(0.0f, 1.0f, 0.0f);
            X3DAUDIO_EMITTER emitter = {};
            const float az = static_cast<float>(azimuth) * kPi / 180.0f;
            emitter.Position = X3DAUDIO_VECTOR(distance * std::sin(az), 0.0f, distance * std::cos(az));
            emitter.OrientFront = X3DAUDIO_VECTOR(-std::sin(az), 0.0f, -std::cos(az)); // facing the listener: same cone gain everywhere
            emitter.OrientTop = X3DAUDIO_VECTOR(0.0f, 1.0f, 0.0f);
            emitter.ChannelCount = 1;
            emitter.CurveDistanceScaler = 1.0f;
            emitter.DopplerScaler = 1.0f;
            emitter.ChannelRadius = 1.0f;
            emitter.InnerRadius = 2.0f;
            emitter.InnerRadiusAngle = X3DAUDIO_PI / 4.0f;
            X3DAUDIO_CONE cone = {};
            cone.InnerAngle = X3DAUDIO_PI / 4;
            cone.OuterAngle = X3DAUDIO_PI / 2;
            cone.InnerVolume = 1.2f;
            cone.OuterVolume = 1.0f;
            emitter.pCone = &cone;
            float matrix[2] = {};
            X3DAUDIO_DSP_SETTINGS settings = {};
            settings.SrcChannelCount = 1;
            settings.DstChannelCount = 2;
            settings.pMatrixCoefficients = matrix;
            X3DAudioCalculate(instance, &listener, &emitter, X3DAUDIO_CALCULATE_MATRIX, &settings);
            const float sum = matrix[0] + matrix[1];
            lowest = std::min(lowest, sum);
            highest = std::max(highest, sum);
        }
        if (!(lowest > 0.0f) || !std::isfinite(highest)) {
            worst = 1e9f; // no usable coefficients at this distance
            continue;
        }
        worst = std::max(worst, 20.0f * std::log10(highest / lowest));
    }
    check(worst < 0.1f, "X3DAudio pans by amplitude: left + right is the voice's distance gain in every direction", fmt("varies by %.3f dB around the listener", worst));
}

void testMessages() {
    std::printf("\n-- plugin messages\n");
    {
        char text[] = "updateSpeakingData:d,5,0,0.5,1,2,3,0,1,0,0.4,";
        CTextMessage message(text, std::strlen(text));
        check(message.getParameterCount() == 11 && std::fabs(message.getParameterAsFloat(10) - 0.4f) < 1e-6f,
            "direct speech update carries the occlusion value", fmt("%.0f parameters, occlusion %.2f", message.getParameterCount(), message.getParameterAsFloat(10)));
    }
    {
        char text[] = "updateSpeakingData:d,5,0,0.5,1,2,3,0,1,0,0.4,0.6,";
        CTextMessage message(text, std::strlen(text));
        check(message.getParameterCount() == 12 && std::fabs(message.getParameterAsFloat(11) - 0.6f) < 1e-6f,
            "direct speech update carries the vehicle cabin value", fmt("%.0f parameters, cabin %.2f", message.getParameterCount(), message.getParameterAsFloat(11)));
    }
    {
        char text[] = "test:1,<null>,3,";
        CTextMessage message(text, std::strlen(text));
        const unsigned char *second = message.getParameter(1);
        check(message.getParameterCount() == 3 && second != nullptr && second[0] == '\0' && message.getParameterAsInt(2) == 3,
            "a <null> value is an empty parameter and does not shift the others", fmt("%.0f parameters", message.getParameterCount()));
        check(message.getParameter(3) == nullptr, "reading past the last parameter returns nothing", "index == count");
    }
    {
        char text[] = "updateSpeakingData:r,7,0,2,1,0.8,1,0,0,0,0,1,0.5,0.3,0,1,10,20,1,0.6,";
        CTextMessage message(text, std::strlen(text));
        check(message.getParameterCount() == 20 && (message.getParameterCount() - 4) / 8 == 2,
            "radio update: 8 values per radio", fmt("%.0f parameters", message.getParameterCount()));
    }
}

// ------------------------------------------------------------------------------------------- render

int render(const std::string &input, const std::string &directory) {
    using tre::dsp::RadioProfile;
    Signal voice;
    if (!readWav(input, voice)) {
        std::fprintf(stderr, "cannot read %s (48 kHz 16-bit PCM WAV)\n", input.c_str());
        return 1;
    }
    if (voice.empty()) {
        std::fprintf(stderr, "%s contains no audio\n", input.c_str());
        return 1;
    }
    auto save = [&directory](const std::string &name, const Signal &mono) {
        const std::string path = directory + "/" + name + ".wav";
        if (!writeWav(path, { &mono })) {
            std::fprintf(stderr, "cannot write %s\n", path.c_str());
        } else {
            std::printf("wrote %s\n", path.c_str());
        }
    };
    auto saveStereo = [&directory](const std::string &name, const Signal &left, const Signal &right) {
        const std::string path = directory + "/" + name + ".wav";
        if (!writeWav(path, { &left, &right })) {
            std::fprintf(stderr, "cannot write %s\n", path.c_str());
        } else {
            std::printf("wrote %s\n", path.c_str());
        }
    };

    for (const float q : { 1.0f, 0.6f, 0.35f, 0.15f }) {
        const std::string suffix = "_q" + std::to_string(static_cast<int>(std::lround(q * 100.0f)));
        save("radio_acre2" + suffix, legacyRadio(voice, q, true));
        save("radio_analog" + suffix, radio(voice, q, RadioProfile::analog, true));
        save("radio_digital" + suffix, radio(voice, q, RadioProfile::digital, true));
    }
    save("radio_digital_q25", radio(voice, 0.25f, RadioProfile::digital, true));
    save("radio_acre2_loudspeaker_q100", legacyRadio(voice, 1.0f, true, true));
    save("radio_analog_loudspeaker_q100", radio(voice, 1.0f, RadioProfile::analog, true, true));

    save("wall_none", voice);
    save("wall_one_wall_occlusion50", occluded(voice, [](size_t) { return 0.5f; }));
    save("wall_heavy_occlusion20", occluded(voice, [](size_t) { return 0.2f; }));

    // Someone in a closed vehicle, heard from outside. The volume drop the mod applies (1 - attenuation) is
    // included, so these compare directly with "wall_none" and the walls.
    for (const auto &vehicle : { std::make_pair("car_50", 0.5f), std::make_pair("tank_60", 0.6f), std::make_pair("car_turned_out_25", 0.25f) }) {
        const float amount = vehicle.second;
        Signal inside = cabined(voice, [amount](size_t) { return amount; });
        const float gain = (1.0f - amount) * (1.0f - amount) * (1.0f - amount); // volume^3 like fnc_processDirectSpeaker
        for (float &sample : inside) {
            sample *= gain;
        }
        save(std::string("vehicle_cabin_") + vehicle.first, inside);
        Signal before = voice;
        for (float &sample : before) {
            sample *= gain;
        }
        save(std::string("vehicle_volume_only_") + vehicle.first, before);
    }

    // Direct speech, stereo (headphones). "acre2" files: panning only; "tre" files: panning plus TRE filtering.
    struct Scene { const char *name; float distance; float talkerFacing; float listenerFacing; float lateral; };
    const Scene scenes[] = {
        { "front_5m", 5.0f, 1.0f, 1.0f, 0.0f },
        { "right_5m", 5.0f, 1.0f, 0.0f, 1.0f },
        { "talker_facing_away_5m", 5.0f, -1.0f, 1.0f, 0.0f },
        { "behind_listener_5m", 5.0f, 1.0f, -1.0f, 0.0f },
        { "front_100m", 100.0f, 1.0f, 1.0f, 0.0f },
    };
    for (const Scene &scene : scenes) {
        Signal left, right;
        spatialize(voice, scene.lateral, 20000.0f, false, left, right);
        saveStereo(std::string("direct_acre2_") + scene.name, left, right);
        const float cutoff = tre::dsp::spatialCutoff(scene.distance, scene.talkerFacing, scene.listenerFacing);
        spatialize(voice, scene.lateral, cutoff, true, left, right);
        saveStereo(std::string("direct_tre_") + scene.name, left, right);
    }

    // 3D headphone audio. Listen with headphones. "hrtf_*": TRE's 3D audio; "pan_*": the panning it replaces
    // (X3DAudio's amplitude panning), both at the same distance gain.
    {
        constexpr float distanceGain = 0.6f;
        constexpr float hrtfGain = distanceGain * kBinauralLevel;
        // The voice walks once around the listener at 2 m in 8 seconds (clockwise: front, right, back, left).
        const size_t lap = static_cast<size_t>(8.0f * kSampleRate);
        Signal long8;
        while (long8.size() < lap) {
            long8.insert(long8.end(), voice.begin(), voice.end());
        }
        long8.resize(lap);
        auto around = [lap](size_t i) { return headDirection(360.0f * static_cast<float>(i) / static_cast<float>(lap), 0.0f); };
        Signal left, right;
        binauralRender(long8, around, [](size_t) { return 2.0f; }, left, right, hrtfGain);
        saveStereo("hrtf_circle_2m", left, right);
        Signal panLeft(lap), panRight(lap);
        for (size_t i = 0; i < lap; ++i) {
            const HeadVector d = around(i - i % 2880);
            panLeft[i] = long8[i] * distanceGain * 0.5f * (1.0f - d.x);
            panRight[i] = long8[i] * distanceGain * 0.5f * (1.0f + d.x);
        }
        saveStereo("pan_circle_2m", panLeft, panRight);

        // Front, right, behind, left, above, below: 2 seconds each.
        struct Spot { const char *name; float azimuth; float elevation; };
        const Spot spots[] = { { "front", 0.0f, 0.0f }, { "right", 90.0f, 0.0f }, { "behind", 180.0f, 0.0f }, { "left", 270.0f, 0.0f },
            { "above", 0.0f, 60.0f }, { "below", 0.0f, -50.0f } };
        for (const Spot &spot : spots) {
            Signal l, r;
            binauralRender(voice, [&spot](size_t) { return headDirection(spot.azimuth, spot.elevation); }, [](size_t) { return 3.0f; }, l, r, hrtfGain);
            saveStereo(std::string("hrtf_") + spot.name + "_3m", l, r);
        }

        // Whisper next to the right ear.
        Signal l, r;
        binauralRender(voice, [](size_t) { return headDirection(90.0f, 0.0f); }, [](size_t) { return 0.25f; }, l, r, 0.25f * kBinauralLevel);
        saveStereo("hrtf_right_ear_25cm", l, r);

        // With the room sound: indoors, street, open field (voice 4 m to the front left).
        struct Place { const char *name; float enclosure; float size; };
        const Place places[] = { { "room", 1.0f, 6.0f }, { "street", 0.35f, 25.0f }, { "field", 0.0f, 60.0f } };
        for (const Place &place : places) {
            tre::dsp::Room room;
            room.setEnvironment(place.enclosure, place.size);
            room.reset();
            binauralRender(voice, [](size_t) { return headDirection(-40.0f, 0.0f); }, [](size_t) { return 4.0f; }, l, r, hrtfGain, 20000.0f, &room);
            saveStereo(std::string("hrtf_with_room_") + place.name + "_4m", l, r);
        }
    }
    return 0;
}

} // namespace

int main(int argc, char **argv) {
    if (argc >= 2 && std::string(argv[1]) == "test") {
        testBasics();
        testRadioAnalog();
        testRadioDigital();
        testOcclusion();
        testCabin();
        testSpatial();
        testBinaural();
        testRoom();
        testX3DAudioPower();
        testMessages();
        std::printf("\n%d of %d checks passed\n", g_checks - g_failures, g_checks);
        return g_failures == 0 ? 0 : 1;
    }
    if (argc == 4 && std::string(argv[1]) == "render") {
        return render(argv[2], argv[3]);
    }
    std::printf("usage:\n  tre_audio_lab test\n  tre_audio_lab render <voice.wav (48 kHz 16-bit)> <output dir>\n");
    return 2;
}
