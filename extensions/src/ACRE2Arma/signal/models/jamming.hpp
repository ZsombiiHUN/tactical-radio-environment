#pragma once
/*
 * TRE jamming: how much a jammer degrades a receiver.
 *
 * Communications jamming is decided by the jamming-to-signal ratio at the receiver. A jammer's signal reaches the
 * receiver like any other transmission (the same propagation model, so distance and terrain count), and adds to the
 * receiver's noise: the effective noise floor becomes N' = N + J (in mW). The wanted signal is then judged against N'
 * instead of N, which is the same as lowering the wanted signal by the rise of the noise floor, N' - N in dB. The game
 * already maps the received level between the radio's sensitivityMin (its noise floor) and sensitivityMax to the
 * signal quality, and compares it with the squelch, so jamming only has to lower the received level by that rise.
 *
 * A barrage jammer spreads its power over its whole band: a receiver only picks up the part inside its own channel.
 *
 * Shared by the extension (process_jamming) and tre_jamming_test. sys_jamming/fnc_getJamming.sqf combines several
 * jammers with the same formula as noiseFloorRise.
 */

namespace tre {
namespace propagation {

// Bandwidth of a VHF/UHF voice channel the receiver listens to (25 kHz channel spacing)
constexpr double kChannelBandwidthMHz = 0.025;

// Antenna gain of a jammer towards the horizon (an omnidirectional whip or mast antenna, without the ground image,
// see kGroundImageGainDb), dBi
constexpr double kJammerAntennaGainDbi = 2.0;

// Does a jammer with this band reach a receiver tuned to fMHz? A channel at the edge of the band is still hit.
bool jammerCovers(double fMHz, double bandMinMHz, double bandMaxMHz);

// Power (mW) of a jammer that falls into one receiver channel: all of it for a jammer narrower than a channel (spot
// jamming), else the channel's share of the band (barrage jamming). 0 when the band does not cover fMHz.
double inChannelPowerMw(double totalPowerMw, double fMHz, double bandMinMHz, double bandMaxMHz);

// Rise (dB, >= 0) of a receiver's noise floor noiseFloorDbm when jamming of jammingDbm is added (both in dBm)
double noiseFloorRise(double noiseFloorDbm, double jammingDbm);

// Sum of several levels in dBm (power addition); -1000 dBm or less counts as nothing
double powerSumDbm(const double *levelsDbm, int count);

} // namespace propagation
} // namespace tre
