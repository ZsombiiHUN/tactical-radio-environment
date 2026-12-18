#pragma once
/*
 * TRE radio propagation: the path loss between two antennas, from published ITU-R methods.
 *
 *  - Terrain: Rec. ITU-R P.452-18 section 4.2, the "delta-Bullington" diffraction model (Bullington construction over
 *    the real terrain profile, corrected by spherical-Earth diffraction over a smooth Earth), on top of free-space
 *    loss. It covers line-of-sight and beyond-the-horizon paths, hills, Earth curvature and paths over the sea.
 *  - Ground cover at each end: Rec. ITU-R P.2108-2 section 3.1 (height gain terminal correction) for trees and
 *    buildings around an antenna that is lower than them.
 *  - Inside a building: Rec. ITU-R P.2109-2 building entry loss (median, traditional building).
 *  - Location variability: Rec. ITU-R P.1812-8 section 4.7, as a smooth, deterministic field (moving a few metres
 *    can help, standing still never flickers).
 *  - Radio noise at the receiver: Rec. ITU-R P.372-18 man-made and galactic noise, which raises the noise floor
 *    above the receiver's own (towns and low VHF are noisy).
 *
 * Units follow the Recommendations: distances in km, heights in m above mean sea level, frequencies in GHz,
 * unless a name says otherwise.
 */

#include <cstdint>
#include <vector>

namespace tre {
namespace propagation {

// Median effective Earth radius: k = 4/3 (standard atmosphere, P.452 equation (6a) with k50 = 4/3)
constexpr double kEarthRadiusKm = 6371.0;
constexpr double kMedianEarthRadiusFactor = 4.0 / 3.0;
constexpr double kEffectiveEarthRadiusKm = kEarthRadiusKm * kMedianEarthRadiusFactor;

// Knife-edge diffraction loss approximation J(v) (P.452 equation (13), P.2108 equation (1)); 0 for v <= -0.78
double knifeEdgeLoss(double v);

// Basic free-space loss (P.452 equation (8) without gaseous attenuation): f in GHz, d in km
double freeSpaceLoss(double fGHz, double dKm);

// A terrain profile from the transmitter (index 0) to the receiver (index n): distances in km, heights in m amsl
struct Profile {
    std::vector<double> d;
    std::vector<double> h;
    double seaFraction = 0.0; // fraction of the path over water, for the spherical-Earth part
};

// Bullington part (P.452 section 4.2.1). With flatProfile set, all profile heights are taken as zero.
double bullingtonLoss(const Profile &profile, double hts, double hrs, double ap, double lambda, bool flatProfile);

// First-term spherical-Earth diffraction loss for an effective Earth radius adft (P.452 section 4.2.2.1),
// vertical polarisation, mixed land/sea path
double firstTermLoss(double dKm, double hte, double hre, double adft, double fGHz, double seaFraction);

// Spherical-Earth diffraction loss (P.452 section 4.2.2) for effective antenna heights hte, hre (m)
double sphericalEarthLoss(double dKm, double hte, double hre, double ap, double fGHz, double seaFraction);

// Smooth-Earth heights at both ends for the diffraction model (P.452 Attachment 2, sections 5.1.6.2 and 5.1.6.3)
void smoothEarthHeights(const Profile &profile, double hts, double hrs, double &hstd, double &hsrd);

// Complete delta-Bullington diffraction loss (P.452 section 4.2.3, equation (40)), median (k = 4/3)
double diffractionLoss(const Profile &profile, double hts, double hrs, double fGHz);

// Loss from terrain standing above the smooth-Earth surface between the antennas (the Bullington part over the real
// profile minus over the smooth surface, as in P.452 section 4.2.3), for short paths where the ground itself is
// accounted for by the two-ray model
double obstacleLoss(const Profile &profile, double hts, double hrs, double fGHz);

// Ground cover around an antenna (P.2108 Table 3)
enum class Clutter : int32_t {
    open = 0,
    suburban = 1,
    urban = 2,
    denseUrban = 3,
    trees = 4
};
Clutter clutterFromInt(int32_t value);

bool isBuiltUp(Clutter clutter);

// Height of the ground cover the long-path terrain loss is computed from: the buildings' height in built-up places
// (at least 10 m), else 10 m (P.2108 Table 3, open/rural)
double clutterHeightFor(Clutter clutter, double clutterHeight);

// P.2108 equations (2a) (buildings) and (2b) (open ground and woodland): loss of an antenna at h (m) below the cover.
// In built-up places never less than (2b), which (2a) undercuts at VHF.
double clutterLoss(Clutter clutter, double clutterHeight, double antennaHeight, double fGHz);

// P.833 section 2.1, woodland: specific attenuation (dB/m), maximum loss Am (dB) and the excess loss of a path that
// runs depth metres through the trees (equation (1))
double vegetationSpecificAttenuation(double fMHz);
double vegetationMaximumLoss(double fMHz);
double vegetationLoss(double fMHz, double depth);

// Horizontal distance (m, at most depth) the path from an antenna travels below a canopyHeight canopy before it rises
// above it. The path leaves at the higher of the angles to the other antenna and to the terrain horizon (P.1812
// equations (8a), (8b)); the ground beneath it comes from the profile. fromTx: the antenna at profile index 0.
double canopyPathLength(const Profile &profile, bool fromTx, double antennaAsl, double otherAsl, double canopyHeight,
                        double depth);

// Two-ray plane-earth loss (or free space before the breakpoint): distance and heights in m
double planeEarthLoss(double fGHz, double distance, double h1, double h2);

// P.2109 median building entry loss for a traditional building, elevation angle of the path at the facade in degrees.
// Frequencies below the model's range (80 MHz) use the 80 MHz value.
double buildingEntryLoss(double fGHz, double elevationDeg);

// P.1812 equation (64): standard deviation of location variability (dB), for the resolution the game cannot see
// (individual ground cover), wa = 100 m
double locationVariabilitySigma(double fGHz);

// P.1812 equation (65): location variability fades out for antennas above the ground cover
double locationHeightFactor(double antennaHeight, double clutterHeight);

// A smooth, deterministic field over the map with zero mean and unit variance (spatial scale ~20 m)
double locationField(double x, double y);

// Environment of the receiving antenna for radio noise (P.372 Table 1)
enum class NoiseEnvironment : int32_t {
    quietRural = 0,
    rural = 1,
    residential = 2,
    city = 3
};
NoiseEnvironment noiseEnvironmentFromInt(int32_t value);

// External noise figure Fa (dB above kTB), man-made (P.372 equation (17)) plus galactic noise, f in MHz
double externalNoiseFigure(NoiseEnvironment environment, double fMHz);

// How much the external noise raises the receiver's noise floor (dB): system noise factor fa + fr - 1 against fr
double noiseRise(NoiseEnvironment environment, double fMHz, double receiverNoiseFigureDb);

// Everything about one end of the link that changes the loss
struct Terminal {
    double x = 0.0, y = 0.0;   // m, map coordinates
    double antennaAsl = 0.0;   // m above sea level
    double groundAsl = 0.0;    // m above sea level (below 0 over the sea bed)
    Clutter clutter = Clutter::open;
    double clutterHeight = 0.0; // m above the ground (buildings' or trees' height)
    double coverDepth = 0.0;    // m of woodland from the antenna towards the other one (in the open: the trees ahead,
                                // clutterHeight their canopy)
    bool prc343 = false;       // stock short-range antenna, set only for voice links
    bool indoor = false;
    double vehicleLoss = 0.0;   // dB, antenna inside a closed vehicle
    NoiseEnvironment noise = NoiseEnvironment::rural;
};

// Loss terms of one link, all in dB (positive = loss)
struct LinkLoss {
    double freeSpace = 0.0;
    double terrain = 0.0;
    double clutter = 0.0;
    double vegetation = 0.0;
    double building = 0.0;
    double vehicle = 0.0;
    double location = 0.0;
    double noise = 0.0;      // rise of the receiver's noise floor, applied to the received level
    double total() const { return freeSpace + terrain + clutter + vegetation + building + vehicle + location + noise; }
};

// Elevation source for the terrain profile; returns the ground height (m amsl, negative under the sea)
class Terrain {
public:
    virtual ~Terrain() = default;
    virtual double elevation(double x, double y) const = 0;
    virtual double spacing() const = 0; // m between samples
};

constexpr double kReceiverNoiseFigureDb = 8.0;

// The radios' antenna gain files are whips over the ground, where the ground's mirror image adds 3 dB (a monopole
// over ground has 5.15 dBi, a dipole in free space 2.15 dBi). The propagation model accounts for the ground itself,
// so this much is taken off the files' gains.
constexpr double kGroundImageGainDb = 3.0;
constexpr uint32_t kMaxProfilePoints = 4000;

// Builds the profile between two terminals, with the sea surface for heights below sea level. Without terrain, the
// ground runs straight from one terminal's ground to the other's.
Profile buildProfile(const Terminal &tx, const Terminal &rx, const Terrain *terrain);

// Loss of the link at frequency fMHz. terrainScale scales the terrain diffraction (1 = as computed).
LinkLoss linkLoss(const Terminal &tx, const Terminal &rx, double fMHz, const Terrain *terrain, double terrainScale);

} // namespace propagation
} // namespace tre
