// TRE audio lab: automatic checks for the audio processing, and offline rendering for listening tests.
//
//   tre_audio_lab test                        run the checks (exit code 0 = all passed)
//   tre_audio_lab render <voice.wav> <dir>    render the scenarios from a 48 kHz 16-bit mono voice recording
//
// Uses the same code as the TeamSpeak plugin (ACRE2Core): tre::dsp (AudioDsp.h), computeSpatialCues
// (SpatialCues.h, including the 3D headphone audio), CFilterRadio (old ACRE2 radio sound, for comparison) and CTextMessage (message parsing).

#include "AudioDsp.h"
#include "PlayerAudio.h"
#include "RadioVoice.h"
#include "RadioNoise.h"
#include "FilterRadio.h"
#include "SpatialCues.h"
#include "TextMessage.h"
#include "RadioBackground.h"

#pragma comment(lib, "xaudio2.lib")

#include <intrin.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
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

// Radio processing for a given pair of radios.
Signal radioWith(const Signal &input, const float quality, const tre::dsp::RadioSetup &setup, const bool noise, const bool loudSpeaker = false,
    tre::dsp::RadioVoice *voiceOut = nullptr) {
    tre::dsp::RadioVoice local;
    tre::dsp::RadioVoice &voice = voiceOut ? *voiceOut : local;
    Signal s = input;
    const int block = 960;
    for (size_t start = 0; start < s.size(); start += block) {
        const int count = static_cast<int>(std::min<size_t>(block, s.size() - start));
        voice.process(s.data() + start, count, quality, setup, noise, loudSpeaker);
    }
    return s;
}

tre::dsp::RadioSetup radios(const tre::dsp::RadioModel transmitter, const tre::dsp::RadioModel receiver, const bool digital = false,
    const tre::dsp::RadioModel speaker = tre::dsp::RadioModel::count) {
    tre::dsp::RadioSetup setup;
    setup.profile = digital ? tre::dsp::RadioProfile::digital : tre::dsp::RadioProfile::analog;
    setup.transmitter = transmitter;
    setup.receiver = receiver;
    setup.speaker = (speaker == tre::dsp::RadioModel::count) ? receiver : speaker;
    return setup;
}

// The mask moved later by `samples` (for codecs with a delay).
std::vector<bool> delayedMask(const std::vector<bool> &mask, const size_t samples) {
    std::vector<bool> out(mask.size(), mask.empty() ? false : mask[0]);
    for (size_t i = samples; i < mask.size(); ++i) {
        out[i] = mask[i - samples];
    }
    return out;
}

// Speech intelligibility estimate, 0..1 (like STOI): correlation of the short-time envelopes in 1/3 octave bands
// (250-3200 Hz) between the clean voice and the processed one, over 384 ms segments. The processed signal may be
// delayed (codecs); the delay is found first. Clean telephone-band speech scores about 1, speech buried in noise or
// broken up low.
float intelligibility(const Signal &clean, const Signal &processed, const size_t skip = 0) {
    constexpr int hop = 480; // 10 ms
    auto envelopes = [hop](const Signal &x, const float centre) {
        tre::dsp::Biquad hp1, hp2, lp1, lp2;
        const float lo = centre / 1.12246f, hi = centre * 1.12246f;
        hp1.highPass(lo, 0.7071f);
        hp2.highPass(lo, 0.7071f);
        lp1.lowPass(hi, 0.7071f);
        lp2.lowPass(hi, 0.7071f);
        tre::dsp::OnePole smooth;
        smooth.setCutoff(30.0f);
        std::vector<float> out;
        for (size_t i = 0; i < x.size(); ++i) {
            const float v = smooth.process(std::fabs(lp2.process(lp1.process(hp2.process(hp1.process(x[i]))))));
            if (i % hop == 0) {
                out.push_back(v);
            }
        }
        return out;
    };
    auto broadband = [](const Signal &x) {
        tre::dsp::OnePole smooth;
        smooth.setCutoff(40.0f);
        std::vector<float> out;
        for (size_t i = 0; i < x.size(); ++i) {
            const float v = smooth.process(std::fabs(x[i]));
            if (i % 48 == 0) {
                out.push_back(v);
            }
        }
        return out;
    };
    // delay of the processed signal, 0..100 ms in 1 ms steps
    const std::vector<float> a = broadband(clean), b = broadband(processed);
    int delay = 0;
    double bestValue = -1e30;
    for (int lag = 0; lag <= 100; ++lag) {
        double sum = 0.0, aa = 0.0, bb = 0.0;
        for (size_t i = skip / 48; i + lag < b.size() && i < a.size(); ++i) {
            sum += static_cast<double>(a[i]) * b[i + lag];
            aa += static_cast<double>(a[i]) * a[i];
            bb += static_cast<double>(b[i + lag]) * b[i + lag];
        }
        const double c = (aa > 0.0 && bb > 0.0) ? sum / std::sqrt(aa * bb) : 0.0;
        if (c > bestValue) {
            bestValue = c;
            delay = lag;
        }
    }
    Signal shifted(processed.size(), 0.0f);
    const size_t d = static_cast<size_t>(delay) * 48;
    for (size_t i = 0; i + d < processed.size(); ++i) {
        shifted[i] = processed[i + d];
    }

    constexpr int segment = 38;
    double total = 0.0;
    int count = 0;
    for (int band = 0; band < 12; ++band) {
        const float centre = 250.0f * std::pow(2.0f, static_cast<float>(band) / 3.0f);
        const std::vector<float> x = envelopes(clean, centre), y = envelopes(shifted, centre);
        float peak = 0.0f;
        for (const float v : x) {
            peak = std::max(peak, v);
        }
        const size_t frames = std::min(x.size(), y.size());
        for (size_t start = skip / hop; start + segment <= frames; start += 10) {
            double mx = 0.0, my = 0.0, energy = 0.0;
            for (int i = 0; i < segment; ++i) {
                mx += x[start + i];
                my += y[start + i];
                energy += static_cast<double>(x[start + i]) * x[start + i];
            }
            if (std::sqrt(energy / segment) < peak * 0.05f) {
                continue; // silence in this band
            }
            mx /= segment;
            my /= segment;
            double xy = 0.0, xx = 0.0, yy = 0.0;
            for (int i = 0; i < segment; ++i) {
                const double dx = x[start + i] - mx, dy = y[start + i] - my;
                xy += dx * dy;
                xx += dx * dx;
                yy += dy * dy;
            }
            total += (xx > 0.0 && yy > 0.0) ? xy / std::sqrt(xx * yy) : 0.0;
            ++count;
        }
    }
    return count ? static_cast<float>(total / count) : 0.0f;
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

    {
        const Signal weak = radio(voice, 0.3f, RadioProfile::analog, true);
        const float weakHiss = db(maskedRms(weak, quiet, true, settle));
        const float weakVoice = db(maskedRms(weak, voiced, true, settle));
        check(weakHiss > -45.0f && weakHiss < weakVoice - 10.0f, "weak signal (q=0.3): clearly audible hiss, but well under the voice",
            fmt("hiss %.1f dBFS, voice %.1f dBFS", weakHiss, weakVoice));
    }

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
        // FM holds the voice level while the carrier fades; a fading weak signal is heard as bursts of noise
        // ("picket fencing"). Measured on the receiver noise with no voice.
        const Signal tone = Signal(static_cast<size_t>(6.0f * kSampleRate), 0.0f);
        auto wobble = [&](const float q) {
            const Signal out = radio(tone, q, RadioProfile::analog, true);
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
        check(steady < 1.0f && fading > 2.0f, "weak signals flutter with the fading (noise bursts), strong ones are steady",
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

// Keep additional voice instances after the existing audio tests. Their default RNG
// seeds depend on construction order, including those used for analog noise.
void testDigitalRecovery() {
    using tre::dsp::RadioModel;
    tre::dsp::FrameLink link;
    tre::dsp::Rng rng(123457u);
    int recoveries = 0;
    bool wasMuted = false;
    for (int i = 0; i < 1000; ++i) {
        const auto state = link.next(0.14f, rng);
        if (wasMuted && state == tre::dsp::FrameLink::good) {
            ++recoveries;
        }
        wasMuted = state == tre::dsp::FrameLink::muted;
    }
    check(recoveries > 10, "steady weak signal recovers repeatedly after burst mutes", fmt("%.0f recoveries", double(recoveries)));

    const Signal voice = speechLike(8.0f, 0.5f);
    const auto prr = radios(RadioModel::prc343, RadioModel::prc343);
    for (const auto &setup : {prr, radios(RadioModel::prc148, RadioModel::prc148, true),
                              radios(RadioModel::prc152, RadioModel::prc152, true)}) {
        tre::dsp::RadioVoice fading;
        radioWith(voice, 0.14f, setup, true, false, &fading);
        check(fading.digitalMutedFrames() > 0 && fading.digitalFrames() - fading.digitalErrorFrames() > 5,
              "weak digital speech has both dropouts and decoded frames",
              fmt("%.0f muted, %.0f decoded", fading.digitalMutedFrames(), fading.digitalFrames() - fading.digitalErrorFrames()));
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
    // the vocoder delays the voice by a frame and the filters (about 30 ms)
    const float silence = db(maskedRms(clean, delayedMask(quiet, static_cast<size_t>(0.03f * kSampleRate)), true, settle));
    check(silence < -60.0f, "digital audio has no hiss in pauses", fmt("%.1f dBFS", silence));

    tre::dsp::RadioVoice fair;
    radio(voice, 0.6f, RadioProfile::digital, true, false, &fair);
    check(fair.digitalErrorFrames() == 0, "fair signal (q=0.6) is still perfectly clean (digital cliff)", fmt("%.0f error frames", fair.digitalErrorFrames()));

    float previous = -1.0f;
    bool increasing = true;
    std::string rates;
    for (const float q : { 0.36f, 0.28f, 0.22f, 0.15f }) {
        tre::dsp::RadioVoice v;
        radio(voice, q, RadioProfile::digital, true, false, &v);
        const float rate = static_cast<float>(v.digitalErrorFrames()) / static_cast<float>(std::max(1, v.digitalFrames()));
        rates += fmt("q=%.2f: %.0f%%  ", q, rate * 100.0f);
        increasing = increasing && rate > previous;
        previous = rate;
    }
    check(increasing, "frame errors rise steeply below the threshold", rates);

    tre::dsp::RadioVoice middle;
    radio(voice, 0.2f, RadioProfile::digital, true, false, &middle);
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
        const Signal out = radio(voice, 0.22f, RadioProfile::digital, true);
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
    {
        // Isolate the pan contribution with zero wet gain and a lateral impulse.
        tre::dsp::Binaural voice;
        Signal impulse(128), left(128), right(128);
        impulse[0] = 1.0f;
        const float pan[2] = {1.0f, 1.0f};
        voice.process(impulse.data(), left.data(), right.data(), 128, headDirection(90.0f, 0.0f),
            5.0f, 0.0f, 1000.0f, 0.5f, pan);
        check(left[0] == 0 && right[0] == 0 && rms(right) > 0 && rms(Signal(left.begin(), left.begin() + 10)) == 0,
            "partial HRTF pan shares the per-ear delay", "");
        check(*std::max_element(right.begin(), right.end()) < 0.2f && rms(left) > 0,
            "partial HRTF pan shares the low-pass filter", "");
    }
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
        // Every instruction set this CPU supports (SSE, AVX2 + FMA, AVX-512) gives the same sound as the plain C++ one:
        // a moving voice (filter crossfades), a near voice, volume changes and silent stretches.
        const Signal voice = speechLike(1.0f, 0.3f);
        auto renderAt = [&](const tre::dsp::SimdLevel level, Signal &l, Signal &r) {
            tre::dsp::setSimdLevel(level);
            tre::dsp::Binaural state;
            l.assign(voice.size(), 0.0f);
            r.assign(voice.size(), 0.0f);
            for (size_t start = 0; start < voice.size(); start += 480) {
                const int frames = static_cast<int>(std::min<size_t>(480, voice.size() - start));
                const size_t callback = start / 480;
                const float azimuth = 200.0f * static_cast<float>(start) / kSampleRate;
                const float gain = (callback % 20 < 3) ? 0.0f : (callback % 7 < 4 ? 1.0f : 0.3f);
                state.process(voice.data() + start, l.data() + start, r.data() + start, frames, headDirection(azimuth, 15.0f),
                    callback < 50 ? 4.0f : 0.4f, gain, callback < 30 ? 20000.0f : 5000.0f);
            }
        };
        const tre::dsp::SimdLevel best = tre::dsp::detectedSimdLevel();
        Signal refLeft, refRight;
        renderAt(tre::dsp::SimdLevel::scalar, refLeft, refRight);
        float peak = 1e-6f;
        for (size_t i = 0; i < refLeft.size(); ++i) {
            peak = std::max(peak, std::max(std::fabs(refLeft[i]), std::fabs(refRight[i])));
        }
        for (int level = static_cast<int>(tre::dsp::SimdLevel::sse); level <= static_cast<int>(best); ++level) {
            Signal l, r;
            renderAt(static_cast<tre::dsp::SimdLevel>(level), l, r);
            float difference = 0.0f;
            for (size_t i = 0; i < l.size(); ++i) {
                difference = std::max(difference, std::max(std::fabs(l[i] - refLeft[i]), std::fabs(r[i] - refRight[i])));
            }
            // std::max drops a NaN difference, so non-finite output must fail on its own
            const bool finite = allFinite(l) && allFinite(r) && allFinite(refLeft) && allFinite(refRight);
            const std::string name = std::string("HRTF with ") + tre::dsp::simdLevelName(static_cast<tre::dsp::SimdLevel>(level))
                + " sounds the same as without";
            check(finite && difference <= peak * 1e-4f, name, fmt("largest difference %.1f dB below the peak", -db(difference / peak)));
        }
        tre::dsp::setSimdLevel(best);
        std::printf("       (HRTF instruction set on this CPU: %s)\n", tre::dsp::simdLevelName(tre::dsp::activeSimdLevel()));
    }
    {
        // A muted voice that comes back very quiet (far away, -74 dB) must be heard, not stay stuck at silence
        const Signal voice = speechLike(1.0f, 0.3f);
        tre::dsp::Binaural state;
        Signal l(480), r(480);
        float peak = 0.0f;
        for (size_t start = 0; start + 480 <= voice.size(); start += 480) {
            const float gain = start < 480 * 20 ? 0.0f : 0.0002f;
            state.process(voice.data() + start, l.data(), r.data(), 480, headDirection(30.0f, 0.0f), 4.0f, gain, 12000.0f);
            if (start >= 480 * 40) {
                for (size_t i = 0; i < 480; ++i) {
                    peak = std::max(peak, std::max(std::fabs(l[i]), std::fabs(r[i])));
                }
            }
        }
        check(peak > 1e-6f, "a muted voice coming back very quiet is heard", fmt("peak %.2g", peak));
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

// Receiver noise of a jammed radio with nobody transmitting (tre::dsp::ReceiverNoise), rendered in 10 ms blocks
// like the mixer callback.
Signal receiverNoise(const float seconds, const float quality, const tre::dsp::RadioSetup &setup, const bool loudSpeaker = false) {
    tre::dsp::ReceiverNoise noise;
    Signal s(static_cast<size_t>(seconds * kSampleRate), 0.0f);
    const int block = 480;
    for (size_t start = 0; start < s.size(); start += block) {
        const int count = static_cast<int>(std::min<size_t>(block, s.size() - start));
        noise.process(s.data() + start, count, quality, setup, loudSpeaker);
    }
    return s;
}

void testJammingNoise() {
    std::printf("\n== Receiver noise of a jammed radio (squelch held open, nobody transmitting)\n");
    using tre::dsp::RadioModel;
    const size_t settle = static_cast<size_t>(0.3f * kSampleRate);
    const tre::dsp::RadioSetup prc152 = radios(RadioModel::prc152, RadioModel::prc152);
    const tre::dsp::RadioSetup prc77 = radios(RadioModel::prc77, RadioModel::prc77);

    // A received voice at full quality, for the level comparison
    const Signal voice = speechLike(3.0f, 0.5f);
    const float voiceLevel = db(rms(radioWith(voice, 1.0f, prc152, true), settle));

    const Signal jammed = receiverNoise(3.0f, 0.0f, prc152);
    const float hiss = db(rms(jammed, settle));
    check(allFinite(jammed), "receiver noise is finite", "");
    check(hiss > voiceLevel - 8.0f && hiss < voiceLevel, "full jamming: clear hiss, a little below a received voice",
        fmt("hiss %.1f dBFS, voice %.1f dBFS", hiss, voiceLevel));

    // No gaps: every 100 ms of it is noise
    float quietest = 0.0f;
    const size_t window = static_cast<size_t>(0.1f * kSampleRate);
    for (size_t start = settle; start + window <= jammed.size(); start += window) {
        quietest = std::min(quietest, db(rms(jammed, start, start + window)) - hiss);
    }
    check(quietest > -6.0f, "the hiss is continuous (no dropouts between mixer callbacks)", fmt("quietest 100 ms %.1f dB below the mean", quietest));

    float peak = 0.0f;
    for (const float v : jammed) {
        peak = std::max(peak, std::fabs(v));
    }
    check(peak <= 1.0f, "receiver noise never clips", fmt("peak %.2f", peak));

    // Some quieting left (weaker jamming): clearly less noise
    const float lighter = db(rms(receiverNoise(3.0f, 0.6f, prc152), settle));
    check(lighter < hiss - 10.0f, "less jamming, less hiss", fmt("q=0 %.1f dBFS, q=0.6 %.1f dBFS", hiss, lighter));

    // Every analog radio has it, through its own receiver and speaker
    const float old = db(rms(receiverNoise(3.0f, 0.0f, prc77), settle));
    const float speaker = db(rms(receiverNoise(3.0f, 0.0f, radios(RadioModel::prc152, RadioModel::prc152, false, RadioModel::vehicleSpeaker), true), settle));
    check(old > voiceLevel - 8.0f && speaker > voiceLevel - 12.0f, "PRC-77 and a vehicle loudspeaker hiss too",
        fmt("PRC-77 %.1f dBFS, rack speaker %.1f dBFS", old, speaker));

    // An encrypted (digital) setup is still played as analog noise: only analog radios are asked for it
    const float digitalAsked = db(rms(receiverNoise(1.0f, 0.0f, radios(RadioModel::prc152, RadioModel::prc152, true)), settle));
    check(std::fabs(digitalAsked - hiss) < 3.0f, "the profile is ignored (always analog FM noise)", fmt("%.1f dBFS", digitalAsked));
}

void testRadioModels() {
    std::printf("\n-- radios\n");
    using tre::dsp::RadioModel;
    using tre::dsp::VoiceCodec;
    std::vector<bool> voiced;
    const Signal voice = speechLike(8.0f, 0.3f, &voiced);
    const std::vector<bool> quiet = quietMask(voiced);
    const size_t settle = static_cast<size_t>(0.5f * kSampleRate);
    const int models = static_cast<int>(RadioModel::count);

    {
        bool roundTrip = true;
        for (int t = 0; t < models; ++t) {
            for (int r = 0; r < models; ++r) {
                for (int k = 0; k < models; ++k) {
                    for (const bool digital : { false, true }) {
                        const tre::dsp::RadioSetup setup = radios(static_cast<RadioModel>(t), static_cast<RadioModel>(r), digital, static_cast<RadioModel>(k));
                        roundTrip = roundTrip && tre::dsp::unpackRadioSetup(tre::dsp::packRadioSetup(setup)) == setup;
                    }
                }
            }
        }
        const tre::dsp::RadioSetup old0 = tre::dsp::unpackRadioSetup(0.0f), old1 = tre::dsp::unpackRadioSetup(1.0f);
        const tre::dsp::RadioSetup junk1 = tre::dsp::unpackRadioSetup(-3.0f), junk2 = tre::dsp::unpackRadioSetup(std::nanf("")),
            junk3 = tre::dsp::unpackRadioSetup(1e9f), junk4 = tre::dsp::unpackRadioSetup(2.0f * 15.0f);
        const bool old = old0 == radios(RadioModel::generic, RadioModel::generic) && old1 == radios(RadioModel::generic, RadioModel::generic, true);
        const bool junk = junk1 == old0 && junk2 == old0 && junk3 == old0 && junk4.transmitter == RadioModel::generic;
        check(roundTrip && old && junk, "radio setup survives the trip to the plugin; 0/1 from old versions and junk mean a generic radio",
            fmt("%.0f models", models));
    }

    {
        auto codec = [](const RadioModel model, const bool digital) { return tre::dsp::codecFor(radios(model, model, digital)); };
        const bool ok = codec(RadioModel::prc343, false) == VoiceCodec::cvsd && codec(RadioModel::prc148, false) == VoiceCodec::fm
            && codec(RadioModel::prc148, true) == VoiceCodec::cvsd && codec(RadioModel::prc152, true) == VoiceCodec::lpc
            && codec(RadioModel::prc117f, true) == VoiceCodec::lpc && codec(RadioModel::prc77, false) == VoiceCodec::fm
            && codec(RadioModel::bf888s, true) == VoiceCodec::fm && codec(RadioModel::intercom, false) == VoiceCodec::wired
            && codec(RadioModel::generic, true) == VoiceCodec::lpc
            && codec(RadioModel::prc163, false) == VoiceCodec::fm && codec(RadioModel::prc163, true) == VoiceCodec::lpc;
        check(ok, "voice coding: PRC-343 always CVSD, PRC-148 CVSD / PRC-152, PRC-163 and PRC-117F vocoder when encrypted, BF-888S analog only, intercom wired",
            "codecFor");
    }

    {
        // Every radio, analog and digital: finite and about as loud as the generic radio. The test voice gets the
        // treble roll-off of real speech (its long-term spectrum falls about 6 dB per octave), otherwise the codecs'
        // slope overload on its unnaturally strong upper harmonics dominates.
        Signal natural = voice;
        {
            tre::dsp::OnePole tilt;
            tilt.setCutoff(700.0f);
            for (float &v : natural) {
                v = tilt.process(v) * 3.0f;
            }
        }
        const float reference = db(rms(radioWith(natural, 1.0f, radios(RadioModel::generic, RadioModel::generic), false), settle));
        float worst = 0.0f;
        std::string worstName = "-";
        bool finite = true;
        for (int m = 0; m < static_cast<int>(RadioModel::count); ++m) {
            if (!tre::dsp::isVoiceModel(static_cast<RadioModel>(m))) continue;
            for (const bool digital : { false, true }) {
                const Signal out = radioWith(natural, 1.0f, radios(static_cast<RadioModel>(m), static_cast<RadioModel>(m), digital), false);
                finite = finite && allFinite(out);
                const float difference = db(rms(out, settle)) - reference;
                if (std::fabs(difference) > std::fabs(worst)) {
                    worst = difference;
                    worstName = std::string(tre::dsp::radioCharacter(static_cast<RadioModel>(m)).name) + (digital ? " digital" : " analog");
                }
            }
        }
        check(finite && std::fabs(worst) < 3.0f, "every radio is about as loud as any other (no volume jumps between radios)",
            fmt("largest difference %+.1f dB", worst) + " (" + worstName + ")");
    }

    {
        const float clean = intelligibility(voice, radioWith(voice, 1.0f, radios(RadioModel::prc148, RadioModel::prc148), true), settle);
        const float weak = intelligibility(voice, radioWith(voice, 0.3f, radios(RadioModel::prc148, RadioModel::prc148), true), settle);
        const float faint = intelligibility(voice, radioWith(voice, 0.15f, radios(RadioModel::prc148, RadioModel::prc148), true), settle);
        check(clean > 0.85f && weak > 0.7f && faint > 0.3f && faint < weak && weak < clean,
            "analog: clear on a good link, still understandable on a weak one, degrading gradually",
            fmt("intelligibility q=1: %.2f, q=0.3: %.2f, q=0.15: %.2f", clean, weak, faint));
    }

    {
        float worst = 1.0f;
        for (const RadioModel model : { RadioModel::prc343, RadioModel::prc148, RadioModel::prc152, RadioModel::prc117f }) {
            for (const float q : { 1.0f, 0.4f }) {
                worst = std::min(worst, intelligibility(voice, radioWith(voice, q, radios(model, model, true), true), settle));
            }
        }
        check(worst > 0.8f, "digital (CVSD and vocoder): clear until the link gets weak", fmt("lowest intelligibility %.2f (q = 1 and 0.4)", worst));
    }

    {
        // PRC-343: digital voice only - no analog hiss on a weak link, crackle instead, then gone
        const tre::dsp::RadioSetup prr = radios(RadioModel::prc343, RadioModel::prc343);
        const std::vector<bool> quietLate = delayedMask(quiet, static_cast<size_t>(0.005f * kSampleRate));
        const float strongPause = db(maskedRms(radioWith(voice, 1.0f, prr, true), quietLate, true, settle));
        const float fmWeakPause = db(maskedRms(radioWith(voice, 0.35f, radios(RadioModel::prc148, RadioModel::prc148), true), quietLate, true, settle));
        const float weakPause = db(maskedRms(radioWith(voice, 0.35f, prr, true), quietLate, true, settle));
        check(strongPause < -55.0f && weakPause < fmWeakPause - 10.0f, "PRC-343 has no analog hiss (digital voice only)",
            fmt("pauses: q=1 %.1f dBFS, q=0.35 %.1f dBFS (analog radio %.1f dBFS)", strongPause, weakPause, fmWeakPause));
        tre::dsp::RadioVoice weakVoice, cleanVoice;
        const Signal crackly = radioWith(voice, 0.2f, radios(RadioModel::prc148, RadioModel::prc148, true), true, false, &weakVoice);
        const Signal clean = radioWith(voice, 1.0f, radios(RadioModel::prc148, RadioModel::prc148, true), true, false, &cleanVoice);
        const float crackle = maxStep(crackly, settle, crackly.size());
        const float smooth = maxStep(clean, settle, clean.size());
        check(cleanVoice.digitalErrorFrames() == 0 && weakVoice.digitalErrorFrames() > 0 && weakVoice.digitalMutedFrames() > 0,
            "CVSD: bit errors on a weak link (crackle bursts) and drop-outs when sync is lost",
            fmt("q=0.2: %.0f errored and %.0f muted of %.0f frames, largest step %.3f (clean %.3f)", weakVoice.digitalErrorFrames(),
                weakVoice.digitalMutedFrames(), weakVoice.digitalFrames(), crackle) + fmt(", clean %.3f", smooth));
    }

    {
        // Vocoder noise pre-processor: background noise between words is suppressed (digital silence)
        Signal noisy = voice;
        tre::dsp::Rng rng(77u);
        for (float &v : noisy) {
            v += rng.bipolar() * 0.006f; // about -45 dBFS of background noise
        }
        const std::vector<bool> quietLate = delayedMask(quiet, static_cast<size_t>(0.03f * kSampleRate));
        const float vocoder = db(maskedRms(radioWith(noisy, 1.0f, radios(RadioModel::prc152, RadioModel::prc152, true), true), quietLate, true, settle));
        const float analog = db(maskedRms(radioWith(noisy, 1.0f, radios(RadioModel::prc152, RadioModel::prc152), true), quietLate, true, settle));
        check(vocoder < analog - 10.0f, "vocoder suppresses the talker's background noise between words, analog passes it",
            fmt("pauses: vocoder %.1f dBFS, analog %.1f dBFS", vocoder, analog));
    }

    {
        // Analog key-up: the squelch opens with a short burst of noise; not on digital, not with noise off
        const Signal silence(static_cast<size_t>(0.3f * kSampleRate), 0.0f);
        const size_t burst = static_cast<size_t>(0.03f * kSampleRate);
        const float analogBurst = db(rms(radioWith(silence, 1.0f, radios(RadioModel::prc77, RadioModel::prc77), true), 0, burst));
        const float analogAfter = db(rms(radioWith(silence, 1.0f, radios(RadioModel::prc77, RadioModel::prc77), true), static_cast<size_t>(0.1f * kSampleRate)));
        const float noNoise = db(rms(radioWith(silence, 1.0f, radios(RadioModel::prc77, RadioModel::prc77), false), 0, burst));
        const float digital = db(rms(radioWith(silence, 1.0f, radios(RadioModel::prc152, RadioModel::prc152, true), true), 0, burst));
        check(analogBurst > -40.0f && analogAfter < analogBurst - 15.0f && noNoise < -80.0f && digital < -80.0f,
            "analog squelch opens with a short noise burst (not digital, not with noise off)",
            fmt("burst %.1f dBFS, after %.1f dBFS, noise off %.1f, digital %.1f", analogBurst, analogAfter, noNoise, digital));
    }

    {
        // Loudspeakers: a vehicle speaker has more body than a handheld's, the BF-888S's cheap speaker distorts
        auto lowShare = [&](const RadioModel speaker) {
            const Signal out = radioWith(voice, 1.0f, radios(RadioModel::generic, RadioModel::generic, false, speaker), false, true);
            return db(rms(lowPassed(lowPassed(out, 400.0f), 400.0f), settle) / rms(out, settle));
        };
        const float vehicle = lowShare(RadioModel::vehicleSpeaker), handheld = lowShare(RadioModel::prc148), prr = lowShare(RadioModel::prc343);
        check(vehicle > handheld + 3.0f && handheld > prr, "loudspeakers: vehicle speaker fuller than a handheld, PRC-343 the thinnest",
            fmt("energy below 400 Hz: vehicle %.1f dB, PRC-148 %.1f dB, PRC-343 %.1f dB", vehicle, handheld, prr));
        auto distortion = [&](const RadioModel speaker) {
            // a loud 1 kHz tone: energy above 1.5 kHz is harmonics made by the speaker
            const Signal out = radioWith(sine(1000.0f, 0.5f, 2.0f), 1.0f, radios(RadioModel::intercom, RadioModel::intercom, false, speaker), false, true);
            return db(rms(highPassed(highPassed(out, 1800.0f), 1800.0f), settle) / rms(out, settle));
        };
        const float cheap = distortion(RadioModel::bf888s), good = distortion(RadioModel::prc117f);
        check(cheap > good + 6.0f, "the BF-888S's cheap speaker distorts, a good one stays clean", fmt("harmonics: BF-888S %.1f dB, PRC-117F %.1f dB", cheap, good));
    }

    {
        // Intercom: wired, wider band than a radio, never any noise. Band measured with a wide-band test signal.
        const tre::dsp::RadioSetup wired = radios(RadioModel::intercom, RadioModel::intercom);
        Signal wide(static_cast<size_t>(3.0f * kSampleRate));
        tre::dsp::Rng rng(5u);
        for (float &v : wide) {
            v = rng.bipolar() * 0.2f;
        }
        const Signal intercomWide = radioWith(wide, 0.0f, wired, true);
        const Signal radioWide = radioWith(wide, 1.0f, radios(RadioModel::prc152, RadioModel::prc152), false);
        const float intercomHigh = db(rms(highPassed(highPassed(intercomWide, 4500.0f), 4500.0f), settle) / rms(intercomWide, settle));
        const float radioHigh = db(rms(highPassed(highPassed(radioWide, 4500.0f), 4500.0f), settle) / rms(radioWide, settle));
        const float pause = db(maskedRms(radioWith(voice, 0.0f, wired, true), quiet, true, settle));
        check(intercomHigh > radioHigh + 10.0f && pause < -60.0f, "intercom: wider band than the radio and no noise (whatever the signal)",
            fmt("energy above 4.5 kHz: intercom %.1f dB, radio %.1f dB; pauses %.1f dBFS", intercomHigh, radioHigh, pause));
    }

    {
        // Switching to another transmitting radio mid-stream does not click
        tre::dsp::RadioVoice v;
        Signal s = voice;
        const int block = 960;
        for (size_t start = 0; start < s.size(); start += block) {
            const int count = static_cast<int>(std::min<size_t>(block, s.size() - start));
            const bool second = start >= s.size() / 2;
            v.process(s.data() + start, count, 1.0f, radios(second ? RadioModel::prc152 : RadioModel::prc148, RadioModel::prc148, second), false, false);
        }
        const size_t middle = s.size() / 2;
        const float step = maxStep(s, middle - 960, middle + 960);
        const float normal = maxStep(s, settle, middle - 960);
        check(allFinite(s) && step <= normal * 1.5f + 0.02f, "switching radios mid-transmission does not click", fmt("step %.3f (normal %.3f)", step, normal));
    }

    {
        // CPU: 32 received radios at once, per voice coding (one second of audio each)
        const Signal input = speechLike(1.0f, 0.3f);
        auto cost = [&](const tre::dsp::RadioSetup &setup) {
            std::vector<tre::dsp::RadioVoice> voices(32);
            // Thread CPU time, so a busy machine pausing this test does not count.
            const auto cpuSeconds = []() {
                FILETIME created, exited, kernel, user;
                GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user);
                const auto value = [](const FILETIME &t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
                return static_cast<double>(value(kernel) + value(user)) * 1e-7;
            };
            const double begin = cpuSeconds();
            for (auto &v : voices) {
                Signal s = input;
                for (size_t start = 0; start < s.size(); start += 960) {
                    v.process(s.data() + start, static_cast<int>(std::min<size_t>(960, s.size() - start)), 0.25f, setup, true, true);
                }
            }
            return cpuSeconds() - begin;
        };
        const double fm = cost(radios(RadioModel::prc148, RadioModel::prc148));
        const double cvsd = cost(radios(RadioModel::prc148, RadioModel::prc148, true));
        const double lpc = cost(radios(RadioModel::prc152, RadioModel::prc152, true));
#if defined(_WIN64)
        constexpr double cpuLimit = 0.5;
#else
        constexpr double cpuLimit = 0.9; // 32-bit builds (32-bit TeamSpeak) lack the wider SIMD; still real time
#endif
        check(std::max({ fm, cvsd, lpc }) < cpuLimit, "32 radios at once run easily in real time",
            fmt("%% of one CPU core: analog %.1f, CVSD %.1f, vocoder %.1f", fm * 100.0, cvsd * 100.0, lpc * 100.0));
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

    // Jammed radios with nobody transmitting: the squelch is held open by the jamming
    save("jammed_idle_prc152", receiverNoise(4.0f, 0.0f, radios(tre::dsp::RadioModel::prc152, tre::dsp::RadioModel::prc152)));
    save("jammed_idle_prc77", receiverNoise(4.0f, 0.0f, radios(tre::dsp::RadioModel::prc77, tre::dsp::RadioModel::prc77)));
    save("jammed_idle_prc152_light", receiverNoise(4.0f, 0.4f, radios(tre::dsp::RadioModel::prc152, tre::dsp::RadioModel::prc152)));

    for (const float q : { 1.0f, 0.6f, 0.35f, 0.15f }) {
        const std::string suffix = "_q" + std::to_string(static_cast<int>(std::lround(q * 100.0f)));
        save("radio_acre2" + suffix, legacyRadio(voice, q, true));
        save("radio_analog" + suffix, radio(voice, q, RadioProfile::analog, true));
        save("radio_digital" + suffix, radio(voice, q, RadioProfile::digital, true));
    }
    save("radio_digital_q25", radio(voice, 0.25f, RadioProfile::digital, true));

    // Every radio: analog (if it has it) and digital (if it has it) at a strong, a weak and a very weak signal,
    // and its loudspeaker. Files: radios/<radio>_<voice>_q<quality>.wav
    {
        using tre::dsp::RadioModel;
        static const char *codecNames[] = { "fm", "cvsd", "vocoder", "wired" };
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(directory + "/radios"), error);
        if (error) {
            std::fprintf(stderr, "cannot create %s/radios: %s\n", directory.c_str(), error.message().c_str());
            return 1;
        }
        for (int m = 0; m < static_cast<int>(RadioModel::count); ++m) {
            if (!tre::dsp::isVoiceModel(static_cast<RadioModel>(m))) continue;
            const RadioModel model = static_cast<RadioModel>(m);
            std::string name = tre::dsp::radioCharacter(model).name;
            std::replace(name.begin(), name.end(), ' ', '_');
            for (const bool digital : { false, true }) {
                const tre::dsp::RadioSetup setup = radios(model, model, digital);
                const tre::dsp::VoiceCodec codec = tre::dsp::codecFor(setup);
                if (digital && codec == tre::dsp::codecFor(radios(model, model, false))) {
                    continue;
                }
                const std::string base = "radios/" + name + "_" + codecNames[static_cast<int>(codec)];
                for (const float q : { 1.0f, 0.3f, 0.18f }) {
                    save(base + "_q" + std::to_string(static_cast<int>(std::lround(q * 100.0f))), radioWith(voice, q, setup, true));
                }
                save(base + "_loudspeaker_q100", radioWith(voice, 1.0f, setup, true, true));
            }
        }
        save("radios/PRC-117F_in_vehicle_rack_loudspeaker_q100", radioWith(voice, 1.0f, radios(RadioModel::prc117f, RadioModel::prc117f, false,
            RadioModel::vehicleSpeaker), true, true));
    }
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

// Prints loudness and intelligibility of every radio at several signal qualities, for tuning.
int analyze(const std::string &input) {
    using tre::dsp::RadioModel;
    Signal voice;
    if (!readWav(input, voice) || voice.empty()) {
        std::fprintf(stderr, "cannot read %s (48 kHz 16-bit PCM WAV)\n", input.c_str());
        return 1;
    }
    const size_t settle = static_cast<size_t>(0.3f * kSampleRate);
    std::printf("%-16s %-6s  level dBFS   intelligibility at q = 1.0 / 0.6 / 0.4 / 0.3 / 0.2 / 0.1\n", "radio", "voice");
    for (int m = 0; m < static_cast<int>(RadioModel::count); ++m) {
            if (!tre::dsp::isVoiceModel(static_cast<RadioModel>(m))) continue;
        const RadioModel model = static_cast<RadioModel>(m);
        for (const bool digital : { false, true }) {
            const tre::dsp::RadioSetup setup = radios(model, model, digital);
            const tre::dsp::VoiceCodec codec = tre::dsp::codecFor(setup);
            if (digital && codec == tre::dsp::codecFor(radios(model, model, false))) {
                continue;
            }
            static const char *codecNames[] = { "fm", "cvsd", "lpc", "wired" };
            std::printf("%-16s %-6s", tre::dsp::radioCharacter(model).name, codecNames[static_cast<int>(codec)]);
            std::printf("  %6.1f     ", db(rms(radioWith(voice, 1.0f, setup, true), settle)));
            for (const float q : { 1.0f, 0.6f, 0.4f, 0.3f, 0.2f, 0.1f }) {
                std::printf(" %.2f", intelligibility(voice, radioWith(voice, q, setup, true), settle));
            }
            std::printf("\n");
        }
    }
    std::printf("loudspeakers (q=1, analog), level relative to the headset:\n");
    for (int m = 0; m < static_cast<int>(RadioModel::count); ++m) {
        const RadioModel model = static_cast<RadioModel>(m);
        const tre::dsp::RadioSetup setup = radios(RadioModel::generic, RadioModel::generic, false, model);
        const float headset = db(rms(radioWith(voice, 1.0f, setup, false, false), settle));
        const Signal speaker = radioWith(voice, 1.0f, setup, false, true);
        std::printf("  %-16s %+5.1f dB  intelligibility %.2f\n", tre::dsp::radioCharacter(model).name, db(rms(speaker, settle)) - headset,
            intelligibility(voice, speaker, settle));
    }
    std::printf("reference: clean voice %.2f, ACRE2 radio q=1 %.2f, q=0.3 %.2f\n", intelligibility(voice, voice, settle),
        intelligibility(voice, legacyRadio(voice, 1.0f, true), settle), intelligibility(voice, legacyRadio(voice, 0.3f, true), settle));
    return 0;
}

// CPU cost of each audio path, for comparing builds. Printed: wall time, best of 3 (precise, for comparing builds).
// Checked: thread CPU time against a generous real-time budget, so a busy machine pausing this test does not fail it.
void testPerformance() {
    std::printf("\n-- performance (32 voices at once, %% of one CPU core, lower is better)\n");
    {
        int brand[12] = {};
        __cpuid(brand, static_cast<int>(0x80000000u));
        if (static_cast<unsigned>(brand[0]) >= 0x80000004u) {
            __cpuid(brand, static_cast<int>(0x80000002u));
            __cpuid(brand + 4, static_cast<int>(0x80000003u));
            __cpuid(brand + 8, static_cast<int>(0x80000004u));
        }
        char name[49] = {};
        std::memcpy(name, brand, 48);
        std::printf("       CPU: %s, HRTF instruction set: %s\n", name, tre::dsp::simdLevelName(tre::dsp::activeSimdLevel()));
    }
    constexpr size_t kCallback = 480;
    constexpr int kVoices = 32;
    const Signal voice = speechLike(3.0f, 0.3f);
    const double audioSeconds = static_cast<double>(voice.size() / kCallback * kCallback) / kSampleRate;
    auto measure = [&](const char *name, const std::function<void()> &body) {
        auto cpuSeconds = []() {
            FILETIME created, exited, kernel, user;
            GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user);
            const auto value = [](const FILETIME &t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
            return static_cast<double>(value(kernel) + value(user)) * 1e-7;
        };
        double best = 1e9;
        double bestCpu = 1e9;
        for (int run = 0; run < 3; ++run) {
            const double cpuBegin = cpuSeconds();
            const auto begin = std::chrono::steady_clock::now();
            body();
            best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count());
            bestCpu = std::min(bestCpu, cpuSeconds() - cpuBegin);
        }
        const double percent = 100.0 * best / audioSeconds;
        const double cpuPercent = 100.0 * bestCpu / audioSeconds;
        check(cpuPercent < 50.0, std::string(name) + " runs in real time",
            fmt("%.2f %% of one CPU core, thread CPU time %.1f %%", percent, cpuPercent));
    };

    Signal l(kCallback), r(kCallback);
    auto binaural = [&](const bool moving, const float gain) {
        std::vector<tre::dsp::Binaural> voices(kVoices);
        for (size_t start = 0; start + kCallback <= voice.size(); start += kCallback) {
            for (int v = 0; v < kVoices; ++v) {
                const float azimuth = static_cast<float>(v) * 11.0f + (moving ? 300.0f * static_cast<float>(start) / kSampleRate : 0.0f);
                voices[static_cast<size_t>(v)].process(voice.data() + start, l.data(), r.data(), static_cast<int>(kCallback),
                    headDirection(azimuth, 0.0f), 4.0f, gain, 12000.0f);
            }
        }
    };
    measure("HRTF, moving voices", [&]() { binaural(true, 1.0f); });
    measure("HRTF, still voices", [&]() { binaural(false, 1.0f); });
    measure("HRTF, muted voices", [&]() { binaural(false, 0.0f); });

    using tre::dsp::RadioModel;
    auto radio = [&](const tre::dsp::RadioSetup &setup, const bool loudSpeaker) {
        std::vector<tre::dsp::RadioVoice> voices(kVoices);
        Signal block(kCallback);
        for (size_t start = 0; start + kCallback <= voice.size(); start += kCallback) {
            for (auto &radioVoice : voices) {
                std::copy(voice.begin() + static_cast<std::ptrdiff_t>(start), voice.begin() + static_cast<std::ptrdiff_t>(start + kCallback), block.begin());
                radioVoice.process(block.data(), static_cast<int>(kCallback), 0.5f, setup, true, loudSpeaker);
            }
        }
    };
    measure("radio, FM (PRC-148)", [&]() { radio(radios(RadioModel::prc148, RadioModel::prc148), false); });
    measure("radio, FM + loudspeaker", [&]() { radio(radios(RadioModel::prc148, RadioModel::prc148), true); });
    measure("radio, CVSD (PRC-148 encrypted)", [&]() { radio(radios(RadioModel::prc148, RadioModel::prc148, true), false); });
    measure("radio, LPC (PRC-152 encrypted)", [&]() { radio(radios(RadioModel::prc152, RadioModel::prc152, true), false); });
}

// ------------------------------------------------------------------------------------- radio background

// Amplitude of one frequency in s[from..] (Goertzel), full scale 1 for a full-scale sine.
float toneAmplitude(const Signal &s, const float frequency, const size_t from = 0) {
    const double w = 2.0 * 3.14159265358979323846 * frequency / kSampleRate;
    const double coefficient = 2.0 * std::cos(w);
    double s1 = 0.0, s2 = 0.0;
    for (size_t i = from; i < s.size(); ++i) {
        const double s0 = s[i] + coefficient * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    const double power = s1 * s1 + s2 * s2 - coefficient * s1 * s2;
    const double count = static_cast<double>(s.size() - from);
    return static_cast<float>(2.0 * std::sqrt(std::max(power, 0.0)) / count);
}

// Talker and listener as the plugins run them: 10 ms blocks. voice and game are -1..1; returns the listener's voice
// (direct speech) and game sound (radio only), -1..1.
void backgroundRoundTrip(const Signal &voice, const Signal &game, Signal &voiceOut, Signal &gameOut, const int channels = 1) {
    tre::dsp::BackgroundEncoder encoder;
    tre::dsp::BackgroundDecoder decoder;
    constexpr int kBlock = 480;
    const size_t n = voice.size();
    voiceOut.assign(n, 0.0f);
    gameOut.assign(n, 0.0f);
    std::vector<short> stream(kBlock * channels);
    std::vector<short> v(kBlock), g(kBlock);
    for (size_t start = 0; start < n; start += kBlock) {
        const int count = static_cast<int>(std::min<size_t>(kBlock, n - start)); // the last block may be shorter
        for (int i = 0; i < count; ++i) {
            for (int c = 0; c < channels; ++c) {
                stream[i * channels + c] = static_cast<short>(std::lrint(std::max(-1.0f, std::min(1.0f, voice[start + i])) * 32767.0f));
            }
        }
        encoder.process(stream.data(), count, channels, game.data() + start);
        decoder.process(stream.data(), count, channels, v.data(), g.data());
        for (int i = 0; i < count; ++i) {
            voiceOut[start + i] = v[i] / 32767.0f;
            gameOut[start + i] = g[i] / 32767.0f;
        }
    }
}

void testRadioBackground() {
    std::printf("\n-- radio background (game sound sent above the voice)\n");
    const size_t settle = static_cast<size_t>(0.1f * kSampleRate); // filters settle
    tre::dsp::Rng rng(11);

    // Players near the talker must not hear the game sound a second time (echo)
    {
        Signal silence(static_cast<size_t>(2.0f * kSampleRate), 0.0f);
        Signal noise(silence.size());
        for (float &x : noise) {
            x = 0.35f * rng.bipolar();
        }
        Signal voiceOut, gameOut;
        backgroundRoundTrip(silence, noise, voiceOut, gameOut);
        const float leak = db(rms(voiceOut, settle) / rms(noise, settle));
        check(leak < -70.0f, "game sound stays out of direct speech (no echo for players next to the talker)", fmt("%.1f dB", leak));
    }

    // Radios get the game sound back: the right frequencies at the right level, nothing mirrored, band 250-3800 Hz
    {
        const float tones[4] = {400.0f, 1000.0f, 2500.0f, 3500.0f};
        Signal game(static_cast<size_t>(2.0f * kSampleRate), 0.0f);
        for (size_t i = 0; i < game.size(); ++i) {
            for (const float f : tones) {
                game[i] += 0.08f * std::sin(2.0f * kPi * f * static_cast<float>(i) / kSampleRate);
            }
        }
        Signal silence(game.size(), 0.0f);
        Signal voiceOut, gameOut;
        backgroundRoundTrip(silence, game, voiceOut, gameOut);
        float worst = 0.0f;
        std::string levels;
        for (const float f : tones) {
            const float error = db(toneAmplitude(gameOut, f, settle) / 0.08f);
            worst = std::max(worst, std::fabs(error));
            levels += fmt("%.0f Hz %+.2f dB  ", f, error);
        }
        check(worst < 1.0f, "radios get the game sound back at the same level", levels);
        // Mirror images of the tones around the band centre (2025 Hz) would mean a sideband leaked through
        float mirror = 0.0f;
        for (const float f : tones) {
            mirror = std::max(mirror, toneAmplitude(gameOut, 2.0f * static_cast<float>(tre::dsp::background::kBandCentre) - f, settle));
        }
        check(db(mirror / 0.08f) < -50.0f, "no mirrored frequencies (clean single sideband)", fmt("%.1f dB", db(mirror / 0.08f)));
    }
    {
        Signal game(static_cast<size_t>(2.0f * kSampleRate), 0.0f);
        for (size_t i = 0; i < game.size(); ++i) {
            game[i] = 0.2f * std::sin(2.0f * kPi * 40.0f * static_cast<float>(i) / kSampleRate)
                + 0.2f * std::sin(2.0f * kPi * 5500.0f * static_cast<float>(i) / kSampleRate);
        }
        Signal silence(game.size(), 0.0f);
        Signal voiceOut, gameOut;
        backgroundRoundTrip(silence, game, voiceOut, gameOut);
        const float outside = db(rms(gameOut, settle) / rms(game, settle));
        check(outside < -40.0f, "rumble and highs outside the band are not sent (radios do not carry them anyway)", fmt("40 Hz + 5.5 kHz: %.1f dB", outside));
    }

    // ACE's hearing and heartbeat sounds need no pause (tre_sys_core_fnc_radioBackgroundPFH): its deafness sound is a
    // 52 Hz rumble with an 8.8 kHz ring (deafness.ogg), the heartbeats are below 250 Hz. They must stay off the radio.
    {
        Signal game(static_cast<size_t>(2.0f * kSampleRate), 0.0f);
        Signal reference(game.size(), 0.0f);
        for (size_t i = 0; i < game.size(); ++i) {
            const float t = static_cast<float>(i) / kSampleRate;
            const float rumble = 0.35f * std::sin(2.0f * kPi * 52.0f * t);
            const float ring = 0.15f * std::sin(2.0f * kPi * 8800.0f * t);
            const float heart = 0.3f * std::sin(2.0f * kPi * 70.0f * t) * (std::fmod(t, 0.8f) < 0.15f ? 1.0f : 0.0f);
            game[i] = rumble + ring + heart;
            reference[i] = 0.08f * std::sin(2.0f * kPi * 1000.0f * t); // a gunshot-band tone, for scale
        }
        Signal silence(game.size(), 0.0f);
        Signal voiceOut, gameOut, referenceOut;
        backgroundRoundTrip(silence, game, voiceOut, gameOut);
        backgroundRoundTrip(silence, reference, voiceOut, referenceOut);
        const float ace = db(rms(gameOut, settle) / rms(game, settle));
        const float battlefield = db(rms(referenceOut, settle) / rms(reference, settle));
        check(ace < -40.0f && std::fabs(battlefield) < 1.0f, "ACE ear ringing and heartbeat stay off the radio (no pause needed for them)",
            fmt("ACE sounds %.1f dB, battlefield %+.1f dB", ace, battlefield));
    }

    // Level report of a transmission (plugin log): what was sent and what arrived
    {
        tre::dsp::BandMeter meter;
        check(meter.peakDb() == tre::dsp::BandMeter::kSilence && meter.rmsDb() == tre::dsp::BandMeter::kSilence,
            "level report: nothing measured reads as silence", fmt("%.0f / %.0f dBFS", meter.peakDb(), meter.rmsDb()));
        std::vector<float> tone(4800);
        for (size_t i = 0; i < tone.size(); ++i) {
            tone[i] = 0.25f * std::sin(2.0f * kPi * 1000.0f * static_cast<float>(i) / kSampleRate);
        }
        meter.add(tone.data(), static_cast<int>(tone.size()));
        std::vector<short> zeros(4800, 0);
        meter.add(zeros.data(), static_cast<int>(zeros.size()));
        const float peak = meter.peakDb();
        const float level = meter.rmsDb();
        // 0.25 peak = -12 dBFS; rms of a sine is 3 dB under its peak, half the time silent another 3 dB
        check(std::fabs(peak - -12.04f) < 0.1f && std::fabs(level - -18.06f) < 0.2f && meter.frames() == 9600,
            "level report: peak and rms of float and 16-bit audio", fmt("peak %.2f, rms %.2f dBFS", peak, level));
    }

    // The voice is untouched below 9 kHz, and nothing of it reaches the radios' game sound
    {
        const Signal speech = speechLike(2.0f, 0.5f);
        Signal voice = speech;
        for (size_t i = 0; i < voice.size(); ++i) {
            voice[i] += 0.05f * std::sin(2.0f * kPi * 13000.0f * static_cast<float>(i) / kSampleRate); // microphone hiss up high
        }
        Signal silence(voice.size(), 0.0f);
        Signal voiceOut, gameOut;
        backgroundRoundTrip(voice, silence, voiceOut, gameOut);
        const float speechLevel = db(rms(voiceOut, settle) / rms(speech, settle));
        const float hiss = db(toneAmplitude(voiceOut, 13000.0f, settle) / 0.05f);
        check(std::fabs(speechLevel) < 0.5f && hiss < -60.0f, "voice keeps its level; only what is above 9 kHz is removed",
            fmt("speech %+.2f dB, 13 kHz %.1f dB", speechLevel, hiss));
        const float crossTalk = db(rms(gameOut, settle) / rms(voice, settle));
        check(crossTalk < -60.0f, "voice (and microphone hiss above 9 kHz) does not leak into the game sound", fmt("%.1f dB", crossTalk));
    }

    // Loud voice plus loud game sound: no wrap-around, stays within 16 bits
    {
        Signal voice(static_cast<size_t>(1.0f * kSampleRate));
        Signal game(voice.size());
        for (size_t i = 0; i < voice.size(); ++i) {
            voice[i] = (i / 100) % 2 ? 1.0f : -1.0f;
            game[i] = tre::dsp::BackgroundLeveller::kPeak * ((i / 37) % 2 ? 1.0f : -1.0f);
        }
        tre::dsp::BackgroundEncoder encoder;
        std::vector<short> stream(voice.size());
        for (size_t i = 0; i < voice.size(); ++i) {
            stream[i] = static_cast<short>(voice[i] * 32767.0f);
        }
        encoder.process(stream.data(), static_cast<int>(stream.size()), 1, game.data());
        int largestStep = 0;
        for (size_t i = 1; i < stream.size(); ++i) {
            largestStep = std::max(largestStep, std::abs(static_cast<int>(stream[i]) - static_cast<int>(stream[i - 1])));
        }
        // A wrap from +32767 to -32768 would be a step of about 65000
        check(largestStep < 60000, "full-scale voice plus game sound does not wrap around", fmt("largest step %.0f", largestStep));
    }

    // Stereo capture (Opus Music channels): both channels carry voice and game sound
    {
        Signal voice = speechLike(1.0f, 0.3f);
        Signal game = sine(1000.0f, 0.1f, 1.0f);
        Signal voiceOut, gameOut;
        backgroundRoundTrip(voice, game, voiceOut, gameOut, 2);
        const float level = db(toneAmplitude(gameOut, 1000.0f, settle) / 0.1f);
        check(std::fabs(level) < 1.0f, "works with stereo capture too", fmt("1 kHz %+.2f dB", level));
    }

    // Game sound buffer between the capture thread and TeamSpeak's capture thread
    {
        tre::dsp::BackgroundRing ring;
        std::vector<float> chunk(480, 0.5f), out(480);
        ring.push(chunk.data(), 480);
        const int early = ring.pop(out.data(), 480);
        check(early == 0 && out[0] == 0.0f, "waits for 30 ms of game sound before playing (no stutter at the start)", fmt("%.0f samples played", early));
        for (int i = 0; i < 3; ++i) {
            ring.push(chunk.data(), 480);
        }
        const int played = ring.pop(out.data(), 480);
        check(played == 480 && out[0] == 0.5f, "then plays it", fmt("%.0f samples", played));
        for (int i = 0; i < 40; ++i) {
            ring.push(chunk.data(), 480); // the consumer stalled: 400 ms piled up
        }
        ring.pop(out.data(), 480);
        check(ring.available() <= tre::dsp::BackgroundRing::kTargetLatency, "falls back to 30 ms delay when audio piles up",
            fmt("%.1f ms buffered", ring.available() / 48.0));
        ring.flush();
        check(ring.available() == 0 && ring.pop(out.data(), 480) == 0, "start of a transmission: old game sound is thrown away", "flush");
        tre::dsp::BackgroundRing full;
        std::vector<float> big(tre::dsp::BackgroundRing::kCapacity + 1000, 0.25f);
        full.push(big.data(), static_cast<int>(big.size()));
        check(full.available() == tre::dsp::BackgroundRing::kCapacity, "nobody transmitting: the buffer fills up and stops, never overwrites",
            fmt("%.0f samples", full.available()));

        // The consumer stalls during a transmission until the buffer runs full: when it resumes, the old audio is
        // thrown away and fresh audio follows (not a late burst of what was captured before the stall)
        tre::dsp::BackgroundRing stalled;
        std::vector<float> fresh(480, 0.9f);
        for (int i = 0; i < 4; ++i) {
            stalled.push(chunk.data(), 480);
        }
        stalled.pop(out.data(), 480); // transmitting
        std::vector<float> old(tre::dsp::BackgroundRing::kCapacity, 0.1f);
        stalled.push(old.data(), static_cast<int>(old.size())); // stall: runs full, the rest is dropped
        const int afterStall = stalled.pop(out.data(), 480);
        for (int i = 0; i < 4; ++i) {
            stalled.push(fresh.data(), 480);
        }
        stalled.pop(out.data(), 480);
        check(afterStall == 0 && out[0] == 0.9f && out[479] == 0.9f, "after the buffer ran full, plays fresh audio, not stale audio",
            fmt("first sample %.2f (0.1 = stale)", out[0]));
    }

    // From the buffer to the encoder (BackgroundFeed, TeamSpeak's capture thread): only sound captured while the gate
    // was open goes out
    {
        constexpr int kBlock = 480;
        std::vector<float> tone(kBlock), click(kBlock, 0.9f), out(kBlock);
        for (int i = 0; i < kBlock; ++i) {
            tone[i] = 0.2f * std::sin(2.0f * 3.14159265f * 1000.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        }
        auto energy = [](const std::vector<float> &v) {
            double e = 0.0;
            for (const float x : v) {
                e += static_cast<double>(x) * x;
            }
            return e;
        };

        // Gate closes (map opened): sound captured afterwards (the map's click) must not go out, even while the
        // fade-out of the sound from before is still running
        tre::dsp::BackgroundRing ring;
        tre::dsp::BackgroundFeed feed;
        feed.restart(ring);
        for (int i = 0; i < 4; ++i) {
            ring.push(tone.data(), kBlock);
        }
        double openEnergy = 0.0;
        for (int i = 0; i < 10; ++i) {
            ring.push(tone.data(), kBlock);
            feed.read(ring, out.data(), kBlock, true, 1.0f, true);
            openEnergy += energy(out);
        }
        feed.read(ring, out.data(), kBlock, false, 1.0f, true); // the closed gate is seen here
        double leaked = 0.0;
        for (int i = 0; i < 10; ++i) {
            ring.push(click.data(), kBlock);
            feed.read(ring, out.data(), kBlock, false, 1.0f, true);
            if (i >= 3) {
                leaked += energy(out); // by now only audio from after the closing is left in the buffer
            }
        }
        check(openEnergy > 1.0 && leaked == 0.0, "gate closed: sound captured after it closed is not sent, even during the fade",
            fmt("open %.1f, leaked %.6f", openEnergy, leaked));

        // Gate opens again: sound captured while it was closed (still in the buffer) is not sent, new sound is
        for (int i = 0; i < 2; ++i) {
            ring.push(click.data(), kBlock);
        }
        feed.read(ring, out.data(), kBlock, true, 1.0f, true);
        const double stale = energy(out);
        double reopened = 0.0;
        for (int i = 0; i < 10; ++i) {
            ring.push(tone.data(), kBlock);
            feed.read(ring, out.data(), kBlock, true, 1.0f, true);
            reopened += energy(out);
        }
        check(stale == 0.0 && reopened > 0.5, "gate opened: sound captured while it was closed is not sent, new sound is",
            fmt("closed-time %.6f, after %.2f", stale, reopened));

        // A listener that cannot take the band joins during the transmission: silence, the buffer keeps moving, and
        // the sound fades in again (no click) when it may go out again
        double suppressed = 0.0;
        for (int i = 0; i < 20; ++i) {
            ring.push(tone.data(), kBlock);
            feed.read(ring, out.data(), kBlock, true, 1.0f, false);
            suppressed += energy(out);
        }
        const bool drained = ring.available() <= tre::dsp::BackgroundRing::kMaxLatency;
        std::vector<float> resumedSound;
        for (int i = 0; i < 12; ++i) {
            ring.push(tone.data(), kBlock);
            feed.read(ring, out.data(), kBlock, true, 1.0f, true);
            resumedSound.insert(resumedSound.end(), out.begin(), out.end());
        }
        const double resumed = energy(resumedSound);
        // The first millisecond after the sound comes back stays far under the tone's 0.2 (fade-in from silence)
        const auto onset = std::find_if(resumedSound.begin(), resumedSound.end(), [](float x) { return x != 0.0f; });
        float firstMs = 1.0f;
        if (onset != resumedSound.end()) {
            firstMs = 0.0f;
            for (auto it = onset; it != resumedSound.end() && it < onset + 48; ++it) {
                firstMs = std::max(firstMs, std::fabs(*it));
            }
        }
        check(suppressed == 0.0 && drained, "channel cannot take the band any more: no game sound, buffer kept fresh",
            fmt("energy %.6f, %d samples buffered", suppressed, ring.available()));
        check(resumed > 0.5 && firstMs < 0.02f, "allowed again: the game sound fades back in without a click",
            fmt("energy %.2f, first ms peak %.4f", resumed, firstMs));

        // A new transmission starts with the gate closed until it is seen open, and with no old audio
        feed.restart(ring);
        ring.push(click.data(), kBlock);
        feed.read(ring, out.data(), kBlock, true, 1.0f, true);
        check(energy(out) == 0.0 && ring.available() <= kBlock, "new transmission: no audio from before it", "restart");

        // ... and the game sound fades in once the buffer has filled (the fade is not used up on the silence before)
        tre::dsp::BackgroundRing startRing;
        tre::dsp::BackgroundFeed startFeed;
        startFeed.restart(startRing);
        std::vector<float> startSound;
        for (int i = 0; i < 12; ++i) {
            startRing.push(tone.data(), kBlock);
            startFeed.read(startRing, out.data(), kBlock, true, 1.0f, true);
            startSound.insert(startSound.end(), out.begin(), out.end());
        }
        const auto startOnset = std::find_if(startSound.begin(), startSound.end(), [](float x) { return x != 0.0f; });
        float startPeak = 1.0f;
        if (startOnset != startSound.end()) {
            startPeak = 0.0f;
            for (auto it = startOnset; it != startSound.end() && it < startOnset + 48; ++it) {
                startPeak = std::max(startPeak, std::fabs(*it));
            }
        }
        check(startPeak < 0.02f && energy(startSound) > 0.5, "start of a transmission: the game sound fades in without a click",
            fmt("first ms peak %.4f", startPeak));
    }

    // The last block of a recording may be shorter than 10 ms: it is processed too
    {
        Signal voice = sine(1000.0f, 0.3f, 0.01f);
        voice.resize(479);
        Signal game(voice.size(), 0.0f), voiceOut, gameOut;
        backgroundRoundTrip(voice, game, voiceOut, gameOut);
        check(rms(voiceOut) > 0.0f, "a recording shorter than one block is processed", fmt("rms %.4f", rms(voiceOut)));
    }

    // Level: closed gate is silent, open gate follows the gain, peaks limited, no clicks when opening
    {
        tre::dsp::BackgroundLeveller leveller;
        Signal loud(static_cast<size_t>(0.5f * kSampleRate));
        for (float &x : loud) {
            x = 0.9f * rng.bipolar();
        }
        Signal closed = loud;
        leveller.setTarget(false, 1.0f);
        leveller.process(closed.data(), static_cast<int>(closed.size()));
        check(rms(closed) == 0.0f, "closed gate (map, dialog, ear ringing...): no game sound", fmt("%.6f", rms(closed)));

        Signal tone = sine(500.0f, 0.1f, 1.0f);
        leveller.reset();
        leveller.setTarget(true, 2.0f);
        leveller.process(tone.data(), static_cast<int>(tone.size()));
        const float gain = toneAmplitude(tone, 500.0f, static_cast<size_t>(0.5f * kSampleRate)) / 0.1f;
        check(std::fabs(gain - 2.0f) < 0.05f, "open gate follows the gain from the game (volume settings, earplugs)", fmt("gain %.3f", gain));
        float step = 0.0f;
        for (size_t i = 1; i < 480; ++i) {
            step = std::max(step, std::fabs(tone[i] - tone[i - 1]));
        }
        check(step < 0.05f, "opening fades in (no click)", fmt("largest step %.4f", step));

        Signal blast = loud;
        leveller.reset();
        leveller.setTarget(true, 8.0f);
        leveller.process(blast.data(), static_cast<int>(blast.size()));
        const float peak = *std::max_element(blast.begin(), blast.end(), [](float a, float b) { return std::fabs(a) < std::fabs(b); });
        check(std::fabs(peak) <= tre::dsp::BackgroundLeveller::kPeak + 1e-6f && allFinite(blast), "explosions are limited (cannot drown the voice)",
            fmt("peak %.3f", std::fabs(peak)));
        Signal bad(480, std::numeric_limits<float>::quiet_NaN());
        leveller.process(bad.data(), 480);
        check(allFinite(bad), "broken input does not poison the stream", "NaN in");
    }

    // CPU: talker encoder + one listener decoder for 10 s of audio
    {
        Signal voice = speechLike(10.0f, 0.4f);
        Signal game(voice.size());
        for (float &x : game) {
            x = 0.2f * rng.bipolar();
        }
        Signal voiceOut, gameOut;
        const auto start = std::chrono::steady_clock::now();
        backgroundRoundTrip(voice, game, voiceOut, gameOut);
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        check(seconds < 0.5 && allFinite(gameOut), "cheap: encoding and decoding 10 s takes well under 5% of a core", fmt("%.1f ms", seconds * 1000.0));
    }
}

// ------------------------------------------------------------------------------ radio background level

// Game sound in the background band (250-3800 Hz), scaled to an RMS
Signal bandNoise(const size_t n, const float level, tre::dsp::Rng &rng) {
    tre::dsp::Biquad hp1, hp2, lp1, lp2;
    hp1.highPass(250.0f, 0.7071f);
    hp2.highPass(250.0f, 0.7071f);
    lp1.lowPass(3800.0f, 0.7071f);
    lp2.lowPass(3800.0f, 0.7071f);
    Signal s(n);
    for (float &x : s) {
        x = lp2.process(lp1.process(hp2.process(hp1.process(rng.bipolar()))));
    }
    const float r = rms(s);
    for (float &x : s) {
        x *= level / std::max(r, 1e-9f);
    }
    return s;
}

// Helicopter cockpit: broadband rotor/engine noise, blade slap about 4.5 times a second, turbine whine
Signal rotorSound(const size_t n, const float level, tre::dsp::Rng &rng) {
    Signal s = bandNoise(n, 1.0f, rng);
    for (size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float slap = std::pow(std::max(0.0f, std::sin(2.0f * kPi * 4.5f * t)), 4.0f);
        s[i] = s[i] * (0.7f + 0.8f * slap) + 0.15f * std::sin(2.0f * kPi * 2200.0f * t) + 0.3f * std::sin(2.0f * kPi * 330.0f * t);
    }
    const float r = rms(s);
    for (float &x : s) {
        x *= level / r;
    }
    return s;
}

// Rifle bursts: 4-round bursts every 1.5 s, each shot a sharp crack with a short decay; quiet in between
Signal gunfireSound(const size_t n, const float peak, tre::dsp::Rng &rng) {
    Signal crack = bandNoise(n, 1.0f, rng);
    Signal s(n, 0.0f);
    const size_t burstEvery = static_cast<size_t>(1.5f * kSampleRate);
    const size_t shotEvery = static_cast<size_t>(0.09f * kSampleRate);
    for (size_t burst = static_cast<size_t>(0.3f * kSampleRate); burst < n; burst += burstEvery) {
        for (int shot = 0; shot < 4; ++shot) {
            const size_t start = burst + static_cast<size_t>(shot) * shotEvery;
            for (size_t i = start; i < n && i < start + static_cast<size_t>(0.08f * kSampleRate); ++i) {
                const float t = static_cast<float>(i - start) / kSampleRate;
                s[i] += crack[i] * std::exp(-t / 0.012f);
            }
        }
    }
    float maximum = 0.0f;
    for (const float x : s) {
        maximum = std::max(maximum, std::fabs(x));
    }
    // Too short for a shot: silence, not NaN
    if (maximum > 0.0f) {
        for (float &x : s) {
            x *= peak / maximum;
        }
    }
    return s;
}

// What the talker's plugin puts in the band: the leveller (gain 1, as the game asks for a player at full volume) and,
// unless old (TRE 1.1.0), the shaper following the voice. Both in 10 ms blocks, like TeamSpeak's capture thread.
// closedFrom/closedTo: the gate is closed for these samples (map opened...): the leveller fades out, then in again.
Signal shapeBackground(const Signal &voice, const Signal &game, const bool old, const float level = 0.5f, const bool headset = false,
    float *voiceLevel = nullptr, const size_t closedFrom = 0, const size_t closedTo = 0) {
    tre::dsp::BackgroundLeveller leveller;
    tre::dsp::BackgroundShaper shaper;
    leveller.setTarget(true, 1.0f);
    Signal out = game;
    out.resize(voice.size(), 0.0f);
    constexpr int kBlock = 480;
    std::vector<short> mic(kBlock);
    for (size_t start = 0; start < out.size(); start += kBlock) {
        const int count = static_cast<int>(std::min<size_t>(kBlock, out.size() - start));
        const bool open = start < closedFrom || start >= closedTo;
        leveller.setTarget(open, 1.0f);
        leveller.process(out.data() + start, count);
        if (!old) {
            for (int i = 0; i < count; ++i) {
                mic[i] = static_cast<short>(std::lrint(std::max(-1.0f, std::min(1.0f, voice[start + i])) * 32767.0f));
            }
            shaper.process(mic.data(), count, 1, out.data() + start, level, headset, open);
        }
    }
    if (voiceLevel != nullptr) {
        *voiceLevel = shaper.voiceLevel();
    }
    return out;
}

float peakOf(const Signal &s, const size_t from = 0) {
    float maximum = 0.0f;
    for (size_t i = from; i < s.size(); ++i) {
        maximum = std::max(maximum, std::fabs(s[i]));
    }
    return maximum;
}

// What a listener's PRC-343 makes of the talker's voice with the band: round trip, voice + game sound, the radio
Signal throughRadio(const Signal &voice, const Signal &band) {
    Signal voiceOut, gameOut;
    backgroundRoundTrip(voice, band, voiceOut, gameOut);
    for (size_t i = 0; i < voiceOut.size(); ++i) {
        voiceOut[i] += gameOut[i];
    }
    using tre::dsp::RadioModel;
    return radioWith(voiceOut, 1.0f, radios(RadioModel::prc343, RadioModel::prc343, true), false);
}

void testBackgroundLevel() {
    std::printf("\n-- radio background level (follows the talker's voice, headset noise-cancelling)\n");
    tre::dsp::Rng rng(23);
    constexpr float kSeconds = 8.0f;
    const size_t skip = static_cast<size_t>(1.5f * kSampleRate); // voice level learned, floor found
    std::vector<bool> voiced;
    const Signal loud = speechLike(kSeconds, 0.5f, &voiced);
    Signal quiet = loud;
    for (float &x : quiet) {
        x *= 0.2f; // 14 dB quieter microphone (or TeamSpeak's AGC off)
    }
    const std::vector<bool> pauses = quietMask(voiced);
    const size_t frames = static_cast<size_t>(kSeconds * kSampleRate);
    const Signal rotor = rotorSound(frames, 0.1f, rng);
    const Signal gunfire = gunfireSound(frames, 0.25f, rng);
    const Signal ambience = bandNoise(rotor.size(), 0.004f, rng);
    auto speechDb = [&](const Signal &v) { return db(maskedRms(v, voiced, true, skip)); };
    auto talkDb = [&](const Signal &g) { return db(maskedRms(g, voiced, true, skip)); };
    auto pauseDb = [&](const Signal &g) { return db(maskedRms(g, pauses, true, skip)); };

    // 1. Voice-to-background gap over rotor noise: the same for a quiet and a loud microphone, and clear
    const float gapOldLoud = speechDb(loud) - talkDb(shapeBackground(loud, rotor, true));
    const float gapOldQuiet = speechDb(quiet) - talkDb(shapeBackground(quiet, rotor, true));
    const Signal newLoud = shapeBackground(loud, rotor, false);
    float learnedQuiet = 0.0f, learnedLoud = 0.0f;
    const Signal newQuiet = shapeBackground(quiet, rotor, false, 0.5f, false, &learnedQuiet);
    shapeBackground(loud, rotor, false, 0.5f, false, &learnedLoud);
    std::printf("   learned voice level: loud %.1f dBFS (speech rms %.1f), quiet %.1f dBFS (speech rms %.1f)\n", db(learnedLoud), speechDb(loud),
        db(learnedQuiet), speechDb(quiet));
    const float gapLoud = speechDb(loud) - talkDb(newLoud);
    const float gapQuiet = speechDb(quiet) - talkDb(newQuiet);
    std::printf("   rotor, voice minus background while speaking: TRE 1.1.0 loud mic %.1f dB, quiet mic %.1f dB; now %.1f dB, %.1f dB\n",
        gapOldLoud, gapOldQuiet, gapLoud, gapQuiet);
    check(std::fabs(gapLoud - gapQuiet) < 2.0f, "quiet and loud microphones get the same voice-to-background balance",
        fmt("loud %.1f dB, quiet %.1f dB (was %.1f / %.1f)", gapLoud, gapQuiet, gapOldLoud, gapOldQuiet));
    check(std::min(gapQuiet, gapLoud) >= 12.0f && std::max(gapQuiet, gapLoud) <= 20.0f,
        "rotor noise while speaking: about 10 dB under the voice plus 6 dB ducking (blade slap on top)", fmt("%.1f / %.1f dB", gapLoud, gapQuiet));
    // Ducking: speaking for 3 s, then silent for 3 s (button held, or talking stopped)
    Signal talkThenSilent = loud;
    std::fill(talkThenSilent.begin() + static_cast<std::ptrdiff_t>(3.0f * kSampleRate), talkThenSilent.begin() + static_cast<std::ptrdiff_t>(6.0f * kSampleRate), 0.0f);
    const Signal ducked = shapeBackground(talkThenSilent, rotor, false);
    const size_t s2 = static_cast<size_t>(2.0f * kSampleRate), s3 = static_cast<size_t>(3.0f * kSampleRate);
    const size_t s4 = static_cast<size_t>(4.0f * kSampleRate), s6 = static_cast<size_t>(6.0f * kSampleRate);
    const float duck = db(rms(ducked, s4, s6)) - db(rms(ducked, s2, s3));
    check(duck > 4.5f && duck < 7.5f, "silent with the button held: the background comes back (6 dB ducking only while speaking)", fmt("%.1f dB", duck));

    // 2. Gunfire keeps its punch: shots come up to about 6 dB under the voice's peaks between words
    {
        const Signal oldShots = shapeBackground(talkThenSilent, gunfire, true);
        const Signal newShots = shapeBackground(talkThenSilent, gunfire, false);
        const Signal shotsSpeaking = shapeBackground(loud, gunfire, false);
        const float voicePeak = db(peakOf(loud, skip));
        const float shotNew = db(peakOf(Signal(newShots.begin() + static_cast<std::ptrdiff_t>(s4), newShots.begin() + static_cast<std::ptrdiff_t>(s6))));
        const float shotOld = db(peakOf(Signal(oldShots.begin() + static_cast<std::ptrdiff_t>(s4), oldShots.begin() + static_cast<std::ptrdiff_t>(s6))));
        const float shotTalking = db(peakOf(shotsSpeaking, skip));
        std::printf("   gunfire peaks, not speaking: TRE 1.1.0 %.1f dBFS, now %.1f dBFS; while speaking now %.1f dBFS (voice peak %.1f dBFS)\n",
            shotOld, shotNew, shotTalking, voicePeak);
        check(shotNew > voicePeak - 10.0f && shotNew <= voicePeak - 4.0f, "gunfire when not speaking: loud, a little under the voice's peaks",
            fmt("shots %.1f dB vs voice peak", shotNew - voicePeak));
        check(shotTalking < voicePeak - 8.0f, "gunfire while speaking stays under the words", fmt("shots %.1f dB vs voice peak", shotTalking - voicePeak));
        check(shotOld - shotNew < 3.0f, "gunfire keeps its punch for a loud talker (at most 3 dB quieter than TRE 1.1.0)",
            fmt("%.1f dB quieter", shotOld - shotNew));
    }

    // 3. Quiet surroundings are left alone between words
    {
        const Signal before = shapeBackground(talkThenSilent, ambience, true);
        const Signal after = shapeBackground(talkThenSilent, ambience, false);
        const float b = db(rms(before, s4, s6)), a = db(rms(after, s4, s6));
        check(std::fabs(b - a) < 1.0f, "quiet surroundings when not speaking: unchanged", fmt("%.1f dB -> %.1f dB", b, a));
    }

    // 4. Headset (crew on the intercom): rotor drone down, gunfire through
    {
        const Signal plain = shapeBackground(loud, rotor, false, 0.5f, false);
        const Signal headset = shapeBackground(loud, rotor, false, 0.5f, true);
        const float cut = talkDb(plain) - talkDb(headset);
        check(cut >= 6.0f && cut <= 12.5f, "headset: steady rotor noise turned down (still audible)", fmt("%.1f dB", cut));
        Signal fight = rotor;
        for (size_t i = 0; i < fight.size(); ++i) {
            fight[i] = 0.5f * rotor[i] + gunfire[i];
        }
        const float shotsPlain = db(peakOf(shapeBackground(loud, fight, false, 0.5f, false), skip));
        const float shotsHeadset = db(peakOf(shapeBackground(loud, fight, false, 0.5f, true), skip));
        check(shotsPlain - shotsHeadset < 3.0f, "headset: a door gun over the rotor still comes through", fmt("%.1f dB quieter", shotsPlain - shotsHeadset));
        std::printf("   headset: rotor %.1f dB quieter (not speaking: %.1f dB)\n", cut,
            db(rms(shapeBackground(talkThenSilent, rotor, false, 0.5f, false), s4, s6)) - db(rms(shapeBackground(talkThenSilent, rotor, false, 0.5f, true), s4, s6)));
        // The gate closes for half a second (map opened) and opens again on the same rotor: the fade-out is not
        // taken for its noise floor, the headset turns it down again within half a second (like at the start of a
        // transmission), not only once the fade-out has left the 1.5 s floor window
        const size_t closeAt = static_cast<size_t>(3.0f * kSampleRate), openAt = static_cast<size_t>(3.5f * kSampleRate);
        const size_t from = static_cast<size_t>(4.0f * kSampleRate), to = static_cast<size_t>(4.8f * kSampleRate);
        const float steady = db(rms(plain, from, to)) - db(rms(headset, from, to));
        const float reopened = db(rms(shapeBackground(loud, rotor, false, 0.5f, false, nullptr, closeAt, openAt), from, to)) -
            db(rms(shapeBackground(loud, rotor, false, 0.5f, true, nullptr, closeAt, openAt), from, to));
        check(std::fabs(steady - reopened) < 2.0f, "headset: rotor turned down again right after the gate reopens",
            fmt("%.1f dB (steady %.1f dB)", reopened, steady));
    }

    // 5. The level setting moves it all: 1 is 6 dB louder than the default 0.5
    {
        const float half = talkDb(shapeBackground(loud, rotor, false, 0.5f));
        const float full = talkDb(shapeBackground(loud, rotor, false, 1.0f));
        check(std::fabs((full - half) - 6.0f) < 1.5f, "level setting 1: 6 dB louder than the default", fmt("%.1f dB", full - half));
    }

    // 6. Understood through a PRC-343: quiet microphone over rotor noise, TRE 1.1.0 against now
    {
        const Signal reference = throughRadio(quiet, Signal(quiet.size(), 0.0f));
        const float clean = intelligibility(quiet, reference, skip);
        const float before = intelligibility(quiet, throughRadio(quiet, shapeBackground(quiet, rotor, true)), skip);
        const float after = intelligibility(quiet, throughRadio(quiet, newQuiet), skip);
        const float afterLoud = intelligibility(loud, throughRadio(loud, newLoud), skip);
        std::printf("   PRC-343 intelligibility, quiet mic over rotor: no background %.2f, TRE 1.1.0 %.2f, now %.2f (loud mic now %.2f)\n",
            clean, before, after, afterLoud);
        check(after > before + 0.1f, "a quiet talker over rotor noise is much easier to understand", fmt("%.2f -> %.2f", before, after));
        check(std::fabs(after - afterLoud) < 0.05f, "quiet and loud microphones are understood equally well", fmt("%.2f vs %.2f", after, afterLoud));
        check(clean - after < 0.15f, "the background costs little intelligibility", fmt("%.2f of %.2f", after, clean));
    }

    // 7. A quiet microphone from the first word, and a talker who was much louder before: speech more than 20 dB under
    //    the learned level is still learned (it used to be taken for noise: the background stayed over the voice)
    {
        auto scaledTo = [&](const Signal &v, const float targetDb) {
            Signal s = v;
            const float k = std::pow(10.0f, (targetDb - speechDb(v)) / 20.0f);
            for (float &x : s) {
                x *= k;
            }
            return s;
        };
        // One shaper for a whole session; learned voice level after each part
        auto session = [&](const std::vector<const Signal *> &parts, const Signal &game, Signal &out, std::vector<float> &learned,
                           const float txSeconds = 0.0f) {
            tre::dsp::BackgroundLeveller leveller;
            tre::dsp::BackgroundShaper shaper;
            leveller.setTarget(true, 1.0f);
            constexpr int kBlock = 480;
            std::vector<short> mic(kBlock);
            out.clear();
            learned.clear();
            size_t at = 0;
            for (const Signal *part : parts) {
                for (size_t start = 0; start + kBlock <= part->size(); start += kBlock, at += kBlock) {
                    if (txSeconds > 0.0f && at > 0 && at % static_cast<size_t>(txSeconds * kSampleRate) == 0) {
                        shaper.restart();
                    }
                    Signal block(game.begin() + static_cast<std::ptrdiff_t>(at % (game.size() - kBlock)),
                        game.begin() + static_cast<std::ptrdiff_t>(at % (game.size() - kBlock) + kBlock));
                    leveller.process(block.data(), kBlock);
                    for (int i = 0; i < kBlock; ++i) {
                        mic[i] = static_cast<short>(std::lrint(std::max(-1.0f, std::min(1.0f, (*part)[start + i])) * 32767.0f));
                    }
                    shaper.process(mic.data(), kBlock, 1, block.data(), 0.5f, false);
                    out.insert(out.end(), block.begin(), block.end());
                }
                learned.push_back(db(shaper.voiceLevel()));
            }
        };
        Signal out;
        std::vector<float> learned;
        for (const float micDb : { -45.0f, -47.0f }) {
            const Signal soft = scaledTo(loud, micDb);
            session({ &soft }, rotor, out, learned);
            const float gap = speechDb(soft) - talkDb(out);
            check(std::fabs(learned[0] - micDb) < 3.0f, "quiet microphone from the first word: its level is learned",
                fmt("%.1f dBFS speech, learned %.1f dBFS", micDb, learned[0]));
            // The learned level stops at -45 dBFS (the shaper's limit): a quieter microphone keeps the background
            // that much less far under it
            const float belowLimit = std::max(0.0f, -45.0f - micDb);
            check(std::fabs(gap + belowLimit - gapLoud) < 2.0f && gap >= 12.0f,
                "quiet microphone from the first word: background as far under the voice as for a loud one (to the -45 dBFS limit)",
                fmt("%.1f dB (loud mic %.1f dB)", gap, gapLoud));
        }
        // Loud (shouting, high gain) for a while, then 28 dB quieter, then loud again; and the same in short transmissions
        const Signal shout = scaledTo(loud, -10.0f), soft = scaledTo(loud, -38.0f), shout2 = scaledTo(loud, -12.0f);
        session({ &shout, &soft, &soft, &shout2 }, rotor, out, learned);
        const size_t softEnd = 3 * loud.size();
        const float softGap = -38.0f - db(maskedRms(Signal(out.begin() + static_cast<std::ptrdiff_t>(softEnd - loud.size() / 2), out.begin() + static_cast<std::ptrdiff_t>(softEnd)),
            std::vector<bool>(voiced.begin() + static_cast<std::ptrdiff_t>(loud.size() / 2), voiced.end()), true, 0));
        check(std::fabs(learned[2] + 38.0f) < 3.0f, "loud talker who gets 28 dB quieter: followed down", fmt("learned %.1f dBFS after %.0f s", learned[2], 2.0f * kSeconds));
        check(softGap >= 12.0f, "loud talker who gets quieter: background back under the voice", fmt("%.1f dB", softGap));
        check(std::fabs(learned[3] + 12.0f) < 2.0f, "then loud again: followed back up", fmt("learned %.1f dBFS", learned[3]));
        session({ &shout, &soft, &soft }, rotor, out, learned, 1.5f);
        check(std::fabs(learned[2] + 38.0f) < 3.0f, "the same in 1.5 s transmissions", fmt("learned %.1f dBFS", learned[2]));
        session({ &shout, &soft, &soft }, rotor, out, learned, 0.25f);
        check(std::fabs(learned[2] + 38.0f) < 3.0f, "quiet speech learned across 250 ms transmissions", fmt("learned %.1f dBFS", learned[2]));
        // Steady noise from the microphone (hum, fan) more than 20 dB under the voice is not speech: alone for 8 s
        // after speaking, it does not bring the threshold down to itself (noise within 20 dB of the voice was always
        // taken for speech: unchanged)
        tre::dsp::Rng humRng(31); // own generator: the other checks keep their random sounds
        Signal hum = bandNoise(loud.size(), 0.0063f, humRng);
        const float humDb = db(rms(hum)); // about -44 dBFS: over the speech gate (-50)
        const Signal talkHum = [&] { Signal s = scaledTo(loud, -16.0f); for (size_t i = 0; i < s.size(); ++i) { s[i] += hum[i]; } return s; }();
        session({ &talkHum, &hum }, rotor, out, learned);
        check(std::fabs(learned[1] - learned[0]) < 0.5f, "steady microphone noise 28 dB under the voice is not learned as a quieter voice",
            fmt("hum %.1f dBFS: %.1f -> %.1f dBFS", humDb, learned[0], learned[1]));
        session({ &talkHum, &hum }, rotor, out, learned, 0.25f);
        check(std::fabs(learned[1] - learned[0]) < 0.5f, "steady hum ignored across 250 ms transmissions",
            fmt("%.1f -> %.1f dBFS", learned[0], learned[1]));
    }

    // Measure both signals at the listener. Most of the blast energy is below the radio band.
    {
        const Signal mic = sine(300.0f, 0.09f, 4.0f);
        Signal game(mic.size(), 0.0f), receivedVoice, receivedGame;
        const Signal rumble = sine(90.0f, 0.09f, 1.0f);
        const Signal body = sine(520.0f, 0.045f, 1.0f);
        const size_t start = static_cast<size_t>(2 * kSampleRate);
        for (size_t i = 0; i < rumble.size(); ++i) {
            game[start + i] = (rumble[i] + body[i]) * std::exp(-static_cast<float>(i) / (0.18f * kSampleRate));
        }
        // Nearby, so with a crack: without one it counts as far away
        tre::dsp::Rng crackRng(37);
        const Signal crack = bandNoise(rumble.size(), 0.12f, crackRng);
        for (size_t i = 0; i < crack.size(); ++i) {
            game[start + i] += crack[i] * std::exp(-static_cast<float>(i) / (0.01f * kSampleRate));
        }
        backgroundRoundTrip(mic, shapeBackground(mic, game, false), receivedVoice, receivedGame);
        auto impactDb = [&](const Signal &s) {
            return db(rms(Signal(s.begin() + start, s.begin() + start + static_cast<size_t>(kSampleRate / 10))));
        };
        const float gap = impactDb(receivedGame) - impactDb(receivedVoice);
        check(gap > -12.0f && gap < 0.0f, "blast stays audible below ongoing speech at receiver", fmt("%+.1f dB", gap));
        Signal paused = mic;
        std::fill(paused.begin() + start / 2, paused.end(), 0.0f);
        Signal quieter = game; // under the limiter with and without speech
        for (float &sample : quieter) {
            sample *= 0.1f;
        }
        const float duck = impactDb(shapeBackground(paused, quieter, false)) - impactDb(shapeBackground(mic, quieter, false));
        // A blast as loud as one nearby: the boost shrinks with distance, so a fainter one has little to suppress
        Signal nearby = game;
        for (float &sample : nearby) {
            sample *= 3.0f;
        }
        const float reduction = impactDb(shapeBackground(mic, nearby, false)) - impactDb(shapeBackground(mic, nearby, false, 0.5f, true));
        check(duck > 3.0f, "speech ducks a blast", fmt("%.1f dB", duck));
        check(reduction > 3.0f, "headset suppresses the blast boost", fmt("%.1f dB", reduction));
        for (float &sample : game) {
            sample *= 0.05f;
        }
        backgroundRoundTrip(mic, shapeBackground(mic, game, false), receivedVoice, receivedGame);
        check(impactDb(receivedGame) < impactDb(receivedVoice) - 20.0f, "faint rumble stays under speech", "");
    }

    // Engines and distance (tester report on 1.2.0-rc.4): a boat at idle sounded like gunshots, far explosions and shots
    // as if next to the talker. Levels as measured in Arma, with the button held in silence after speaking.
    {
        const size_t length = static_cast<size_t>(8 * kSampleRate);
        const size_t from = static_cast<size_t>(4 * kSampleRate); // the talker is silent from 3 s on
        Signal talk = loud;
        talk.resize(length, 0.0f);
        std::fill(talk.begin() + static_cast<std::ptrdiff_t>(3 * kSampleRate), talk.end(), 0.0f);
        auto loudest = [&](const Signal &s) { // loudest 50 ms, dBFS
            const size_t window = static_cast<size_t>(0.05f * kSampleRate);
            float maximum = 0.0f;
            for (size_t i = from; i + window <= s.size(); i += window / 5) {
                maximum = std::max(maximum, rms(s, i, i + window));
            }
            return db(maximum);
        };
        // How much louder the talker's plugin makes the part of a sound that the radio carries
        auto lift = [&](const Signal &game) {
            Signal voiceOut, before, after;
            backgroundRoundTrip(talk, game, voiceOut, before);
            backgroundRoundTrip(talk, shapeBackground(talk, game, false), voiceOut, after);
            return loudest(after) - loudest(before);
        };
        // The same for the body of a blast at 5 s: its crack comes first and always reaches the limiter
        auto blastLift = [&](const Signal &game) {
            Signal voiceOut, before, after;
            backgroundRoundTrip(talk, game, voiceOut, before);
            backgroundRoundTrip(talk, shapeBackground(talk, game, false), voiceOut, after);
            const size_t body = static_cast<size_t>(5.03f * kSampleRate), end = static_cast<size_t>(5.15f * kSampleRate);
            return db(rms(after, body, end)) - db(rms(before, body, end));
        };
        // Rumble with some body, and a crack when it is near
        auto hits = [&](const float first, const float every, const float decay, const float level, const float crackLevel = 0.0f) {
            const Signal crack = bandNoise(length, 1.0f, rng);
            Signal s(length, 0.0f);
            for (float at = first; at < 7.5f; at += every) {
                const size_t start = static_cast<size_t>(at * kSampleRate);
                for (size_t i = start; i < length; ++i) {
                    const float t = static_cast<float>(i - start) / kSampleRate;
                    s[i] += level * std::exp(-t / decay) * (2.0f * std::sin(2.0f * kPi * 90.0f * t) + std::sin(2.0f * kPi * 520.0f * t));
                    s[i] += crackLevel * std::exp(-t / 0.01f) * crack[i];
                }
            }
            return s;
        };
        const float engine = lift(hits(0.0f, 0.4f, 0.1f, 0.05f));
        check(engine < 2.0f, "engine at idle is not boosted like a blast", fmt("%+.1f dB", engine));
        const float nearBlast = blastLift(hits(5.0f, 10.0f, 0.18f, 0.06f, 0.12f));
        const float farBlast = blastLift(hits(5.0f, 10.0f, 0.18f, 0.06f)); // as loud: Arma plays them so at 1 km
        check(nearBlast > 2.0f, "near blast is still boosted", fmt("%+.1f dB", nearBlast));
        check(farBlast < 1.0f, "far blast is not boosted", fmt("%+.1f dB", farBlast));

        // A shot out of dead silence (no wind, no rain) is not taken for steady sound and turned down
        {
            Signal bang(length, 0.0f);
            const Signal noise = bandNoise(length, 0.1f, rng);
            const size_t start = static_cast<size_t>(5 * kSampleRate), end = start + static_cast<size_t>(0.4f * kSampleRate);
            std::copy(noise.begin() + static_cast<std::ptrdiff_t>(start), noise.begin() + static_cast<std::ptrdiff_t>(end), bang.begin() + static_cast<std::ptrdiff_t>(start));
            const Signal sent = shapeBackground(talk, bang, false);
            const float drop = db(rms(sent, start + 960, start + 3360)) - db(rms(sent, end - 2400, end));
            check(drop < 2.0f, "long bang out of silence is not turned down as steady noise", fmt("%.1f dB", drop));
        }

        // Pressing the button next to an engine: no burst of noise before its level is known
        for (const bool headset : { false, true }) {
            Signal quiet(length, 0.0f);
            const Signal sent = shapeBackground(quiet, bandNoise(length, 0.12f, rng), false, 0.5f, headset);
            float burst = 0.0f;
            for (size_t i = 0; i < static_cast<size_t>(0.3f * kSampleRate); i += 960) {
                burst = std::max(burst, rms(sent, i, i + 960));
            }
            const float over = db(burst) - db(rms(sent, from));
            check(over < 6.0f, headset ? "no burst of rotor noise at the start of a pilot's transmission" : "no burst of engine noise at the start of a transmission",
                fmt("%+.1f dB over what follows", over));
        }

        // Rumble too deep for the radio (a tank next to the talker) does not turn the shots down
        {
            const Signal shots = gunfireSound(length, 0.1f, rng);
            Signal withRumble = shots;
            const Signal rumble = sine(45.0f, 0.12f, 8.0f);
            for (size_t i = 0; i < length; ++i) {
                withRumble[i] += rumble[i];
            }
            Signal voiceOut, alone, together;
            backgroundRoundTrip(talk, shapeBackground(talk, shots, false), voiceOut, alone);
            backgroundRoundTrip(talk, shapeBackground(talk, withRumble, false), voiceOut, together);
            const float lost = loudest(alone) - loudest(together);
            check(lost < 4.0f, "rumble below the radio's band does not turn shots down", fmt("%.1f dB", lost));
        }

        // At the listener: the radio's AGC follows the voice, so a shot keeps its distance in the pauses
        auto listen = [&](const Signal &game, const bool voiceKnown) {
            Signal voiceOut, gameOut;
            backgroundRoundTrip(talk, shapeBackground(talk, game, false), voiceOut, gameOut);
            Signal heard = voiceOut;
            for (size_t i = 0; i < heard.size(); ++i) {
                heard[i] += gameOut[i];
            }
            tre::dsp::RadioVoice radioVoice;
            const auto setup = radios(tre::dsp::RadioModel::prc343, tre::dsp::RadioModel::prc343, true);
            for (size_t i = 0; i < heard.size(); i += 960) {
                const int count = static_cast<int>(std::min<size_t>(960, heard.size() - i));
                radioVoice.process(heard.data() + i, count, 1.0f, setup, 0.0f, false, voiceKnown ? voiceOut.data() + i : nullptr);
            }
            return heard;
        };
        auto speech = [&](const Signal &heard) { return db(rms(heard, static_cast<size_t>(1.5f * kSampleRate), static_cast<size_t>(3 * kSampleRate))); };
        auto battle = [&](const float shots, const float rumble) { // shots over the steady noise of a battle
            Signal s = gunfireSound(length, shots, rng);
            const Signal steady = bandNoise(length, rumble, rng);
            for (size_t i = 0; i < length; ++i) {
                s[i] += steady[i];
            }
            return s;
        };
        const Signal farShots = listen(battle(0.02f, 0.006f), true); // peak of a machine gun at 1-2 km
        const Signal closeShots = listen(battle(0.5f, 0.006f), true);
        const float farGap = loudest(farShots) - speech(farShots);
        const float closeGap = loudest(closeShots) - speech(closeShots);
        check(farGap < -4.0f, "distant fire in a pause stays well under the voice", fmt("%+.1f dB", farGap));
        check(closeGap - farGap > 5.0f, "close shots clearly louder than distant ones", fmt("%.1f dB", closeGap - farGap));
        const Signal silence(length, 0.0f);
        const float change = speech(listen(silence, true)) - speech(listen(silence, false));
        check(std::fabs(change) < 0.5f, "speech without game sound is as loud as before", fmt("%+.2f dB", change));

        // A bump of the microphone (60 ms, near full scale) in quiet speech: the speech is back soon after it. The gain
        // still holds in a pause that follows speech, with some microphone noise in it.
        const Signal quiet = speechLike(8.0f, 0.05f);
        auto gainAfter = [&](const bool bump) {
            tre::dsp::Agc agc;
            float energy = 0.0f;
            int counted = 0;
            for (size_t i = 0; i < quiet.size(); ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float x = bump && t >= 3.0f && t < 3.06f ? 0.95f * std::sin(2513.27f * t) : quiet[i];
                const float y = agc.process(x, x);
                if (t >= 5.0f && t < 7.0f) {
                    energy += y * y;
                    ++counted;
                }
            }
            return db(std::sqrt(energy / static_cast<float>(counted)));
        };
        const float bumped = gainAfter(true) - gainAfter(false);
        check(bumped > -3.0f, "a bump of the microphone does not keep quiet speech turned down", fmt("%+.1f dB, 2-4 s after it", bumped));

        for (const float hiss : {0.001f, 0.002f}) { // microphone noise, all the time
            Signal talkThenPause = speechLike(4.0f, 0.3f);
            const size_t spoken = talkThenPause.size();
            talkThenPause.resize(spoken + static_cast<size_t>(2 * kSampleRate), 0.0f);
            const Signal noise = bandNoise(talkThenPause.size(), hiss, rng);
            tre::dsp::Agc agc;
            float speaking = 0.0f;
            for (size_t i = 0; i < talkThenPause.size(); ++i) {
                if (i == spoken) {
                    speaking = agc.gain();
                }
                const float x = talkThenPause[i] + noise[i];
                agc.process(x, x);
            }
            const float rise = db(agc.gain() / speaking);
            check(rise < 1.0f, "microphone noise in a pause does not raise the gain", fmt("noise %.3f: %+.1f dB", hiss, rise));
        }
    }

    // 8. Safe: never over the limit, broken input, starts with a sensible voice level
    {
        Signal blast = bandNoise(rotor.size(), 0.9f, rng);
        const Signal limited = shapeBackground(loud, blast, false, 1.0f);
        check(peakOf(limited) <= tre::dsp::BackgroundLeveller::kPeak + 1e-6f && allFinite(limited), "never over the leveller's limit",
            fmt("peak %.3f", peakOf(limited)));
        tre::dsp::BackgroundShaper shaper;
        Signal bad(480, std::numeric_limits<float>::quiet_NaN());
        std::vector<short> mic(480, 1000);
        shaper.process(mic.data(), 480, 1, bad.data(), std::numeric_limits<float>::quiet_NaN(), true);
        check(allFinite(bad), "broken input does not poison the stream", "NaN in");
        const Signal shortFire = gunfireSound(static_cast<size_t>(0.2f * kSampleRate), 0.25f, rng);
        check(allFinite(shortFire), "a recording too short for a shot: silent gunfire, not NaN", "0.2 s");
        check(std::fabs(tre::dsp::BackgroundShaper().voiceLevel() - tre::dsp::BackgroundShaper::kDefaultVoiceLevel) < 1e-6f,
            "before the first word: a typical voice level", "");
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 4; ++i) {
            shapeBackground(loud, rotor, false, 0.5f, true);
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 4.0;
        check(ms < 40.0, "cheap: 8 s of audio in well under 1% of a core", fmt("%.1f ms", ms));
    }
}

// Before/after recordings for listening: the voice with game sound, through a PRC-343, TRE 1.1.0 and now.
// game.wav (optional, 48 kHz mono) replaces the built-in rotor sound in the rotor files.
int renderBackgroundLevel(const std::string &voicePath, const std::string &directory, const std::string &gamePath) {
    Signal voice;
    if (!readWav(voicePath, voice) || voice.empty()) {
        std::fprintf(stderr, "cannot read %s (48 kHz 16-bit PCM WAV)\n", voicePath.c_str());
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(directory), error);
    if (error || !std::filesystem::is_directory(std::filesystem::path(directory), error)) {
        std::fprintf(stderr, "cannot create %s: %s\n", directory.c_str(), error ? error.message().c_str() : "not a directory");
        return 1;
    }
    float peak = peakOf(voice);
    for (float &x : voice) {
        x *= 0.5f / std::max(peak, 1e-6f);
    }
    Signal quiet = voice;
    for (float &x : quiet) {
        x *= 0.2f;
    }
    tre::dsp::Rng rng(5);
    Signal rotor = rotorSound(voice.size(), 0.1f, rng);
    if (!gamePath.empty()) {
        Signal game;
        if (!readWav(gamePath, game) || game.empty()) {
            std::fprintf(stderr, "cannot read %s\n", gamePath.c_str());
            return 1;
        }
        for (size_t i = 0; i < rotor.size(); ++i) {
            rotor[i] = game[i % game.size()];
        }
    }
    const Signal gunfire = gunfireSound(voice.size(), 0.25f, rng);
    const Signal ambience = bandNoise(voice.size(), 0.004f, rng);
    Signal fight(voice.size());
    for (size_t i = 0; i < fight.size(); ++i) {
        fight[i] = gunfire[i] + ambience[i] * 4.0f;
    }
    Signal doorGun(voice.size());
    for (size_t i = 0; i < doorGun.size(); ++i) {
        doorGun[i] = 0.5f * rotor[i] + gunfire[i];
    }
    bool written = true;
    auto save = [&directory, &written](const std::string &name, Signal s) {
        // Radio output can be quiet: same gain for every file so they compare
        for (float &x : s) {
            x = std::max(-1.0f, std::min(1.0f, x * 2.0f));
        }
        const std::string path = directory + "/" + name + ".wav";
        if (writeWav(path, {&s})) {
            std::printf("wrote %s\n", path.c_str());
        } else {
            std::fprintf(stderr, "cannot write %s\n", path.c_str());
            written = false;
        }
    };
    struct Case { const char *name; const Signal *voice; const Signal *game; bool headset; };
    const Case cases[] = {
        { "rotor_quietmic", &quiet, &rotor, false },
        { "rotor_loudmic", &voice, &rotor, false },
        { "rotor_pilot_headset", &voice, &rotor, true },
        { "rotor_pilot_headset_quietmic", &quiet, &rotor, true },
        { "doorgun_pilot_headset", &voice, &doorGun, true },
        { "firefight_loudmic", &voice, &fight, false },
        { "firefight_quietmic", &quiet, &fight, false },
        { "quiet_surroundings", &voice, &ambience, false },
    };
    for (const Case &c : cases) {
        save(std::string(c.name) + "_1old", throughRadio(*c.voice, shapeBackground(*c.voice, *c.game, true)));
        save(std::string(c.name) + "_2new", throughRadio(*c.voice, shapeBackground(*c.voice, *c.game, false, 0.5f, c.headset)));
    }
    save("rotor_quietmic_3new_level1", throughRadio(quiet, shapeBackground(quiet, rotor, false, 1.0f)));
    return written ? 0 : 1;
}

// Offline radio background for codec tests (extensions/tests/background_codec_check.py): the talker's stream from a
// voice and a game sound recording, and the listener's split of a (codec-decoded) stream.
int backgroundEncode(const std::string &voicePath, const std::string &gamePath, const std::string &outPath) {
    Signal voice, game;
    if (!readWav(voicePath, voice) || !readWav(gamePath, game)) {
        std::fprintf(stderr, "cannot read the input files\n");
        return 1;
    }
    game.resize(voice.size(), 0.0f);
    tre::dsp::BackgroundLeveller leveller;
    leveller.setTarget(true, 1.0f);
    leveller.process(game.data(), static_cast<int>(game.size()));
    Signal stream;
    tre::dsp::BackgroundEncoder encoder;
    constexpr int kBlock = 480;
    stream.assign(voice.size(), 0.0f);
    std::vector<short> block(kBlock);
    for (size_t start = 0; start < voice.size(); start += kBlock) {
        const int count = static_cast<int>(std::min<size_t>(kBlock, voice.size() - start));
        for (int i = 0; i < count; ++i) {
            block[i] = static_cast<short>(std::lrint(std::max(-1.0f, std::min(1.0f, voice[start + i])) * 32767.0f));
        }
        encoder.process(block.data(), count, 1, game.data() + start);
        for (int i = 0; i < count; ++i) {
            stream[start + i] = block[i] / 32767.0f;
        }
    }
    return writeWav(outPath, {&stream}) ? 0 : 1;
}

int backgroundDecode(const std::string &streamPath, const std::string &voicePath, const std::string &gamePath) {
    Signal stream;
    if (!readWav(streamPath, stream)) {
        std::fprintf(stderr, "cannot read %s\n", streamPath.c_str());
        return 1;
    }
    tre::dsp::BackgroundDecoder decoder;
    constexpr int kBlock = 480;
    Signal voice(stream.size(), 0.0f), game(stream.size(), 0.0f);
    std::vector<short> in(kBlock), v(kBlock), g(kBlock);
    for (size_t start = 0; start < stream.size(); start += kBlock) {
        const int count = static_cast<int>(std::min<size_t>(kBlock, stream.size() - start));
        for (int i = 0; i < count; ++i) {
            in[i] = static_cast<short>(std::lrint(std::max(-1.0f, std::min(1.0f, stream[start + i])) * 32767.0f));
        }
        decoder.process(in.data(), count, 1, v.data(), g.data());
        for (int i = 0; i < count; ++i) {
            voice[start + i] = v[i] / 32767.0f;
            game[start + i] = g[i] / 32767.0f;
        }
    }
    return (writeWav(voicePath, {&voice}) && writeWav(gamePath, {&game})) ? 0 : 1;
}

} // namespace

int main(int argc, char **argv) {
    if (argc >= 2 && std::string(argv[1]) == "test") {
        testBasics();
        testRadioAnalog();
        testRadioDigital();
        testRadioModels();
        testJammingNoise();
        testOcclusion();
        testCabin();
        testSpatial();
        testBinaural();
        testRoom();
        {
            using namespace tre::dsp;
            check(sidetoneGain(0, 0, 0, 2) == 0 && sidetoneGain(1, -1, 0, 2) == .25f
                && sidetoneGain(1, -1, 1, 2) == 0 && sidetoneGain(1, 1, 0, 2) == 0
                && sidetoneGain(1, 1, 1, 2) == .25f && sidetoneGain(1, 1, 0, 1) == .25f, "sidetone off and ear routing", "");
            SidetoneFilter filter;
            BackgroundRing ring;
            float impulse[480] = {1};
            for (float &x : impulse) x = filter.process(x);
            ring.push(impulse, 480);
            check(ring.pop(impulse, 480, nullptr, 1) == 480 && impulse[0] > .2f && std::fabs(impulse[479]) < .001f,
                "filtered sidetone available on first block", "");
            ring.push(impulse, 480);
            ring.flush();
            check(ring.pop(impulse, 480, nullptr, 1) == 0 && impulse[0] == 0, "sidetone clears on release", "");
        }
        using namespace tre::dsp;
        check(unitLevel(-1) == 0 && unitLevel(2) == 1 && unitLevel(NAN) == 0, "player audio inputs bounded", "");
        check(roomLevel(.3f, 0) == 0 && roomLevel(.3f, 1) == .3f, "room endpoints", "");
        {
            RadioVoice dry, full;
            std::vector<float> zero(4800), hiss(4800);
            dry.process(zero.data(), 4800, .35f, RadioProfile::analog, 0.f, false);
            full.process(hiss.data(), 4800, .35f, RadioProfile::analog, 1.f, false);
            check(peakOf(zero) < 1e-5f && peakOf(hiss) > .001f, "FM noise endpoints", "");
        }
        testX3DAudioPower();
        testMessages();
        testRadioBackground();
        testBackgroundLevel();
        testPerformance();
        testDigitalRecovery();
        std::printf("\n%d of %d checks passed\n", g_checks - g_failures, g_checks);
        return g_failures == 0 ? 0 : 1;
    }
    if (argc == 3 && std::string(argv[1]) == "analyze") {
        return analyze(argv[2]);
    }
    if (argc == 4 && std::string(argv[1]) == "render") {
        return render(argv[2], argv[3]);
    }
    if ((argc == 4 || argc == 5) && std::string(argv[1]) == "bglevel") {
        return renderBackgroundLevel(argv[2], argv[3], argc == 5 ? argv[4] : "");
    }
    if (argc == 5 && std::string(argv[1]) == "bgencode") {
        return backgroundEncode(argv[2], argv[3], argv[4]);
    }
    if (argc == 5 && std::string(argv[1]) == "bgdecode") {
        return backgroundDecode(argv[2], argv[3], argv[4]);
    }
    std::printf("usage:\n  tre_audio_lab test\n  tre_audio_lab render <voice.wav (48 kHz 16-bit)> <output dir>\n  tre_audio_lab analyze <voice.wav>\n"
                "  tre_audio_lab bglevel <voice.wav> <dir> [game.wav]          radio background level: before/after through a PRC-343\n"
                "  tre_audio_lab bgencode <voice.wav> <game.wav> <stream.wav>   radio background: talker's stream\n"
                "  tre_audio_lab bgdecode <stream.wav> <voice.wav> <game.wav>   radio background: listener's split\n");
    return 2;
}
