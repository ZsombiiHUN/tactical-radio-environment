#pragma once
#include <atomic>
#include <cmath>

namespace tre {
namespace dsp {
inline float unitLevel(float x) {
    return !(x > 0) ? 0 : (x >= 1 ? 1 : x);
}
inline float blendPan(float pan, float binaural, float strength) {
    return pan * (1 - strength) + binaural * strength;
}
// First-order high and low cuts for local microphone monitoring at 48 kHz.
struct SidetoneFilter {
    float low = 0, high = 0;
    float process(float x) {
        low += 0.34f * (x - low);
        high += 0.04f * (low - high);
        return low - high;
    }
};
inline float sidetoneGain(float amount, int ear, int channel, int channels) {
    const bool audible = channels == 1 || (channel == 0 && ear <= 0) || (channel == 1 && ear >= 0);
    return audible ? 0.25f * amount : 0.0f;
}
inline float roomLevel(float wet, float strength) {
    return wet * strength;
}
}
}
