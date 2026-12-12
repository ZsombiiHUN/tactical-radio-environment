// Manual check of the radio background's game sound capture (GameAudioCapture): captures what one process plays
// for some seconds and writes it to a WAV file. Not part of run_tests.py: it needs a sound device and a process
// that plays something.
//
//   tre_capture_test <process id> <seconds> <out.wav>
//
// Prints whether the capture started, how many samples arrived and their level.

#include "GameAudioCapture.h"
#include "RadioBackground.h"
#include "Log.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <thread>
#include <vector>

int main(int argc, char **argv) {
    if (argc != 4) {
        std::printf("usage: tre_capture_test <process id> <seconds> <out.wav>\n");
        return 2;
    }
    const uint32_t processId = static_cast<uint32_t>(std::strtoul(argv[1], nullptr, 10));
    const double seconds = std::atof(argv[2]);
    g_Log = new Log("tre_capture_test.log"); // GameAudioCapture logs like the plugin does

    tre::dsp::BackgroundRing ring;
    tre::GameAudioCapture capture(ring);
    capture.setProcess(processId);

    std::vector<float> captured;
    std::vector<float> block(480);
    bool started = false;
    const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (std::chrono::steady_clock::now() < end) {
        started = started || capture.isCapturing();
        while (ring.available() >= 480 + tre::dsp::BackgroundRing::kTargetLatency) {
            ring.pop(block.data(), 480);
            captured.insert(captured.end(), block.begin(), block.end());
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    capture.stop();

    double sum = 0.0;
    float peak = 0.0f;
    for (const float x : captured) {
        sum += static_cast<double>(x) * x;
        peak = (std::max)(peak, std::fabs(x));
    }
    const double rms = captured.empty() ? 0.0 : std::sqrt(sum / static_cast<double>(captured.size()));
    std::printf("capture started: %s\nsamples: %zu (%.2f s)\nrms: %.6f (%.1f dBFS)\npeak: %.6f\n", started ? "yes" : "no", captured.size(),
        static_cast<double>(captured.size()) / 48000.0, rms, 20.0 * std::log10((std::max)(rms, 1e-12)), peak);

    std::ofstream file(argv[3], std::ios::binary);
    if (!file) {
        std::printf("cannot write %s\n", argv[3]);
        return 1;
    }
    const uint32_t dataSize = static_cast<uint32_t>(captured.size() * 2);
    auto put32 = [&file](const uint32_t v) { file.write(reinterpret_cast<const char *>(&v), 4); };
    auto put16 = [&file](const uint16_t v) { file.write(reinterpret_cast<const char *>(&v), 2); };
    file.write("RIFF", 4);
    put32(36u + dataSize);
    file.write("WAVEfmt ", 8);
    put32(16u);
    put16(1u);
    put16(1u);
    put32(48000u);
    put32(96000u);
    put16(2u);
    put16(16u);
    file.write("data", 4);
    put32(dataSize);
    for (const float x : captured) {
        put16(static_cast<uint16_t>(static_cast<int16_t>(std::lround((std::max)(-1.0f, (std::min)(1.0f, x)) * 32767.0f))));
    }
    file.close();
    if (file.fail()) {
        std::printf("writing %s failed (the WAV file is incomplete)\n", argv[3]);
        return 1;
    }
    return started && !captured.empty() ? 0 : 1;
}
