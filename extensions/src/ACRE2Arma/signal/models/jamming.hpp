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
 * jammingLevelDbm is what process_jamming computes once it has the receiver's antenna gain (propagation.cpp,
 * process_jammer); tre_jamming_test calls it directly. sys_jamming/fnc_handleJammingReturn.sqf adds the levels of
 * several jammers as powers, and fnc_jammedSignal.sqf applies noiseFloorRise (the engine test harness checks it).
 */

#include "propagation_core.hpp"

namespace tre {
namespace propagation {

// Bandwidth of a VHF/UHF voice channel the receiver listens to (25 kHz channel spacing)
constexpr double kChannelBandwidthMHz = 0.025;

// Antenna gain of a jammer towards the horizon (an omnidirectional whip or mast antenna, without the ground image,
// see kGroundImageGainDb), dBi
constexpr double kJammerAntennaGainDbi = 2.0;

// Level that stands for "no jamming" (dBm), JAM_NONE in sys_jamming
constexpr double kNoJammingDbm = -1000.0;

// Jammers fade out over the last kCutoffFadePart of the cut-off distance: linearly in dB from their real level to
// kCutoffFadeTargetDbm at the cut-off, so the step to nothing at the cut-off is far below any radio's noise floor
// (sensitivityMin is -110 dBm or less; 30 dB below the floor raises it by 0.004 dB)
constexpr double kCutoffFadePart = 0.2;
constexpr double kCutoffFadeTargetDbm = -150.0;

// Does a jammer with this band reach a receiver tuned to fMHz? A channel at the edge of the band is still hit.
bool jammerCovers(double fMHz, double bandMinMHz, double bandMaxMHz);

// Power (mW) of a jammer that falls into one receiver channel: all of it for a jammer narrower than a channel (spot
// jamming), else the channel's share of the band (barrage jamming). 0 when the band does not cover fMHz.
double inChannelPowerMw(double totalPowerMw, double fMHz, double bandMinMHz, double bandMaxMHz);

// Rise (dB, >= 0) of a receiver's noise floor noiseFloorDbm when jamming of jammingDbm is added (both in dBm)
double noiseFloorRise(double noiseFloorDbm, double jammingDbm);

// Received level (dBm) of a transmission: power plus antenna gains, minus the antennas' internal losses and the path
// loss. Used by process_signal and process_jamming.
double linkBudgetDbm(double powerMw, double txGainDbi, double txInternalLossDb, double rxGainDbi, double rxInternalLossDb,
                     double pathLossDb);

// A jammer level at distanceM from the jammer, faded out towards the cut-off (see kCutoffFadePart);
// kNoJammingDbm beyond the cut-off
double cutoffFadeDbm(double levelDbm, double distanceM, double cutoffM);

// One jammer and one receiving antenna
struct JammerLink {
    Terminal jammer;
    Terminal rx;
    double fMHz = 0.0;
    double powerMw = 0.0;               // whole jammer
    double bandMinMHz = 0.0;
    double bandMaxMHz = 0.0;
    double rxGainDbi = 0.0;             // receiving antenna towards the jammer, without the ground image
    double rxInternalLossDb = 0.0;
    double cutoffM = 5000.0;            // straight (3D) distance between the antennas
    double terrainScale = 1.0;
};

// Jamming level (dBm) inside the receiver's channel, kNoJammingDbm for none (off band, no power, beyond the cut-off,
// or a result that is not a finite number). breakdown gets the path loss parts when the link is computed.
double jammingLevelDbm(const JammerLink &link, const Terrain *terrain, LinkLoss *breakdown = nullptr);

} // namespace propagation
} // namespace tre
