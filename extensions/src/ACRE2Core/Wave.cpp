#include "Wave.h"
#include <cstdint>
#include <cstring>

// RIFF chunks are little-endian and padded to even byte boundaries.
std::vector<short> decodeWave(const std::vector<char>& bytes) {
    if (bytes.size() < 12 || memcmp(bytes.data(), "RIFF", 4) || memcmp(bytes.data() + 8, "WAVE", 4)) return {};

    bool pcm = false;
    for (size_t pos = 12; pos + 8 <= bytes.size();) {
        const char* chunk = bytes.data() + pos;
        uint32_t size;
        memcpy(&size, chunk + 4, sizeof(size));
        pos += 8;
        if (size > bytes.size() - pos) return {};

        if (!memcmp(chunk, "fmt ", 4) && size >= 16) {
            uint16_t format, channels, bits;
            memcpy(&format, chunk + 8, 2);
            memcpy(&channels, chunk + 10, 2);
            memcpy(&bits, chunk + 22, 2);
            // WAVE_FORMAT_EXTENSIBLE carries the real format in its sub-format GUID
            if (format == 0xFFFE && size >= 40) {
                memcpy(&format, chunk + 32, 2);
            }
            // Any sample rate: played at 48 kHz like the old file loader did, so such sounds still work
            pcm = format == 1 && channels == 1 && bits == 16;
        } else if (!memcmp(chunk, "data", 4) && pcm && size && size % 2 == 0) {
            std::vector<short> samples(size / sizeof(short));
            memcpy(samples.data(), bytes.data() + pos, size);
            return samples;
        }
        pos += size + (size & 1);
    }
    return {};
}
