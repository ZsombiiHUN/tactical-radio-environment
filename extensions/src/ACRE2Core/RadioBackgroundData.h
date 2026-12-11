#pragma once
/*
 * Filters of the radio background band, baked by tools/background_bake.py (elliptic, 48 kHz, second-order sections
 * b0, b1, b2, a1, a2). The constants below must match the ones in that script.
 */

namespace tre {
namespace dsp {
namespace background {

constexpr double kShift = 11500.0;     // Hz: game sound frequency f is sent at kShift + f
constexpr double kBandLow = 250.0;     // Hz: game sound band sent
constexpr double kBandHigh = 3800.0;
constexpr double kBandCentre = (kBandLow + kBandHigh) / 2.0;

constexpr int kVoiceLowPassSections = 5;
constexpr int kWeaverLowPassSections = 5;
constexpr int kListenerLowPassSections = 5;

extern const double kVoiceLowPass[kVoiceLowPassSections][5];
extern const double kWeaverLowPass[kWeaverLowPassSections][5];
extern const double kListenerLowPass[kListenerLowPassSections][5];

} // namespace background
} // namespace dsp
} // namespace tre
