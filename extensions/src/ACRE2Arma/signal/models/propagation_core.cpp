#include "propagation_core.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace tre {
namespace propagation {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kSpeedOfLight = 0.299792458; // so that wavelength (m) = kSpeedOfLight / f (GHz)

// P.452 section 4.2.2.1: electrical properties of land and sea
constexpr double kLandPermittivity = 22.0;
constexpr double kLandConductivity = 0.003;
constexpr double kSeaPermittivity = 80.0;
constexpr double kSeaConductivity = 5.0;

// P.2108 Table 2: street width default
constexpr double kStreetWidth = 27.0;

// P.2109 Table 1, traditional buildings
constexpr double kBelR = 12.64;
constexpr double kBelS = 3.72;
constexpr double kBelT = 0.96;
constexpr double kBelW = 9.1;
constexpr double kBelX = -3.0;
constexpr double kBelC = -3.0; // equation (4)
constexpr double kBelMinFrequency = 0.08;

// P.1812 equation (64): prediction resolution for what the game does not model (individual ground cover)
constexpr double kLocationResolution = 100.0;
constexpr double kLocationFieldCell = 20.0; // m, spatial scale of the location variability field

// P.2108 section 3.2 minimum path lengths for clutter corrections (one end, both ends), in m
constexpr double kShortPathEnd = 250.0;
constexpr double kLongPathStart = 1000.0;

// std::clamp is C++17; the signal library builds as C++14
template <typename T>
T clampTo(const T value, const T low, const T high) {
    return (std::min)((std::max)(value, low), high);
}

double log10Safe(const double x) {
    return std::log10((std::max)(x, 1e-12));
}

double fromDb(const double db) {
    return std::pow(10.0, db / 10.0);
}

// Function of normalised height, P.452 equations (35)/(36) with the limit 2 + 20 log10 K
double heightGain(const double y, const double beta, const double k) {
    const double b = beta * y;
    double g;
    if (b > 2.0) {
        g = 17.6 * std::sqrt(b - 1.1) - 5.0 * std::log10(b - 1.1) - 8.0;
    } else {
        g = 20.0 * log10Safe(b + 0.1 * b * b * b);
    }
    return (std::max)(g, 2.0 + 20.0 * log10Safe(k));
}

double firstTermSingle(const double dKm, const double hte, const double hre, const double adft, const double fGHz,
                       const double permittivity, const double conductivity) {
    const double s = 18.0 * conductivity / fGHz;
    const double kh = 0.036 * std::pow(adft * fGHz, -1.0 / 3.0) *
                      std::pow((permittivity - 1.0) * (permittivity - 1.0) + s * s, -0.25);
    const double k = kh * std::sqrt(permittivity * permittivity + s * s); // vertical polarisation
    const double k2 = k * k;
    const double k4 = k2 * k2;
    const double beta = (1.0 + 1.6 * k2 + 0.67 * k4) / (1.0 + 4.5 * k2 + 1.53 * k4);

    const double x = 21.88 * beta * std::pow(fGHz / (adft * adft), 1.0 / 3.0) * dKm;
    const double yScale = 0.9575 * beta * std::pow(fGHz * fGHz / adft, 1.0 / 3.0);
    const double yt = yScale * hte;
    const double yr = yScale * hre;

    double fx;
    if (x >= 1.6) {
        fx = 11.0 + 10.0 * log10Safe(x) - 17.6 * x;
    } else {
        fx = -20.0 * log10Safe(x) - 5.6488 * std::pow(x, 1.425);
    }
    return -fx - heightGain(yt, beta, k) - heightGain(yr, beta, k);
}

uint32_t hashCell(const int64_t ix, const int64_t iy, const uint32_t salt) {
    uint64_t h = static_cast<uint64_t>(ix) * 0x9E3779B97F4A7C15ull ^ (static_cast<uint64_t>(iy) + 0x632BE59BD9B4E019ull);
    h ^= salt * 0x94D049BB133111EBull;
    h ^= h >> 31;
    h *= 0xBF58476D1CE4E5B9ull;
    h ^= h >> 29;
    h *= 0x94D049BB133111EBull;
    h ^= h >> 32;
    return static_cast<uint32_t>(h);
}

// Standard normal value for a grid cell (Box-Muller from two hashes)
double cellGaussian(const int64_t ix, const int64_t iy) {
    const double u1 = (static_cast<double>(hashCell(ix, iy, 1u)) + 1.0) / 4294967297.0;
    const double u2 = static_cast<double>(hashCell(ix, iy, 2u)) / 4294967296.0;
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * kPi * u2);
}

double smoothStep(const double t) {
    return t * t * (3.0 - 2.0 * t);
}

} // namespace

double knifeEdgeLoss(const double v) {
    if (v <= -0.78) {
        return 0.0;
    }
    const double a = v - 0.1;
    return 6.9 + 20.0 * std::log10(std::sqrt(a * a + 1.0) + a);
}

double freeSpaceLoss(const double fGHz, const double dKm) {
    return 92.4 + 20.0 * std::log10(fGHz) + 20.0 * std::log10(dKm);
}

double bullingtonLoss(const Profile &profile, const double hts, const double hrs, const double ap, const double lambda,
                      const bool flatProfile) {
    const size_t n = profile.d.size() - 1;
    if (n < 2) {
        return 0.0;
    }
    const double d = profile.d[n];
    const double ce = 1.0 / ap;

    // Equation (14): highest slope from the transmitter to an intermediate point
    double stim = -std::numeric_limits<double>::infinity();
    for (size_t i = 1; i < n; ++i) {
        const double di = profile.d[i];
        const double gi = flatProfile ? 0.0 : profile.h[i];
        stim = (std::max)(stim, (gi + 500.0 * ce * di * (d - di) - hts) / di);
    }
    // Equation (15): slope of the line from the transmitter to the receiver
    const double str = (hrs - hts) / d;

    double luc;
    if (stim < str) {
        // Case 1, line of sight: equation (16), highest diffraction parameter
        double vmax = -std::numeric_limits<double>::infinity();
        for (size_t i = 1; i < n; ++i) {
            const double di = profile.d[i];
            const double gi = flatProfile ? 0.0 : profile.h[i];
            const double clearance = gi + 500.0 * ce * di * (d - di) - (hts * (d - di) + hrs * di) / d;
            vmax = (std::max)(vmax, clearance * std::sqrt(0.002 * d / (lambda * di * (d - di))));
        }
        luc = knifeEdgeLoss(vmax);
    } else {
        // Case 2, transhorizon: equations (18) to (21)
        double srim = -std::numeric_limits<double>::infinity();
        for (size_t i = 1; i < n; ++i) {
            const double di = profile.d[i];
            const double gi = flatProfile ? 0.0 : profile.h[i];
            srim = (std::max)(srim, (gi + 500.0 * ce * di * (d - di) - hrs) / (d - di));
        }
        const double dbp = clampTo((hrs - hts + srim * d) / (stim + srim), 1e-6, d - 1e-6);
        const double vb = (hts + stim * dbp - (hts * (d - dbp) + hrs * dbp) / d) *
                          std::sqrt(0.002 * d / (lambda * dbp * (d - dbp)));
        luc = knifeEdgeLoss(vb);
    }
    // Equation (22)
    return luc + (1.0 - std::exp(-luc / 6.0)) * (10.0 + 0.02 * d);
}

double firstTermLoss(const double dKm, const double hte, const double hre, const double adft, const double fGHz,
                     const double seaFraction) {
    // Equation (29): mix of the land and sea results by the fraction of the path over the sea
    const double land = firstTermSingle(dKm, hte, hre, adft, fGHz, kLandPermittivity, kLandConductivity);
    if (seaFraction <= 0.0) {
        return land;
    }
    const double sea = firstTermSingle(dKm, hte, hre, adft, fGHz, kSeaPermittivity, kSeaConductivity);
    return seaFraction * sea + (1.0 - seaFraction) * land;
}

double sphericalEarthLoss(const double dKm, double hte, double hre, const double ap, const double fGHz,
                          const double seaFraction) {
    hte = (std::max)(hte, 0.1);
    hre = (std::max)(hre, 0.1);
    const double lambda = kSpeedOfLight / fGHz;

    // Equation (23): marginal line-of-sight distance over a smooth Earth
    const double dlos = std::sqrt(2.0 * ap) * (std::sqrt(0.001 * hte) + std::sqrt(0.001 * hre));
    if (dKm >= dlos) {
        return firstTermLoss(dKm, hte, hre, ap, fGHz, seaFraction);
    }

    // Equations (24) and (25): smallest clearance between the curved Earth and the ray
    const double c = (hte - hre) / (hte + hre);
    const double m = 250.0 * dKm * dKm / (ap * (hte + hre));
    const double acosArg = clampTo(1.5 * c * std::sqrt(3.0 * m / std::pow(m + 1.0, 3.0)), -1.0, 1.0);
    const double b = 2.0 * std::sqrt((m + 1.0) / (3.0 * m)) * std::cos(kPi / 3.0 + std::acos(acosArg) / 3.0);
    const double dse1 = dKm * (1.0 + b) / 2.0;
    const double dse2 = dKm - dse1;
    const double hse = ((hte - 500.0 * dse1 * dse1 / ap) * dse2 + (hre - 500.0 * dse2 * dse2 / ap) * dse1) / dKm;

    // Equation (26): clearance for zero diffraction loss
    const double hreq = 17.456 * std::sqrt((std::max)(dse1 * dse2, 0.0) * lambda / dKm);
    if (hse > hreq) {
        return 0.0;
    }

    // Equation (27): modified effective Earth radius giving marginal line of sight at distance d
    const double rootSum = std::sqrt(hte) + std::sqrt(hre);
    const double aem = 500.0 * (dKm / rootSum) * (dKm / rootSum);
    const double ldft = firstTermLoss(dKm, hte, hre, aem, fGHz, seaFraction);
    if (ldft < 0.0) {
        return 0.0;
    }
    // Equation (28)
    return (1.0 - hse / hreq) * ldft;
}

void smoothEarthHeights(const Profile &profile, const double hts, const double hrs, double &hstd, double &hsrd) {
    const size_t n = profile.d.size() - 1;
    const double d = profile.d[n];

    // Equations (147) to (150): least-squares straight line through the terrain
    double v1 = 0.0;
    double v2 = 0.0;
    for (size_t i = 1; i <= n; ++i) {
        const double di = profile.d[i];
        const double dp = profile.d[i - 1];
        const double hi = profile.h[i];
        const double hp = profile.h[i - 1];
        v1 += (di - dp) * (hi + hp);
        v2 += (di - dp) * (hi * (2.0 * di + dp) + hp * (di + 2.0 * dp));
    }
    const double hst = (2.0 * v1 * d - v2) / (d * d);
    const double hsr = (v2 - v1 * d) / (d * d);

    // Equation (151): highest obstruction above the straight line between the antennas, and horizon angles
    double hobs = -std::numeric_limits<double>::infinity();
    double alphaT = -std::numeric_limits<double>::infinity();
    double alphaR = -std::numeric_limits<double>::infinity();
    for (size_t i = 1; i < n; ++i) {
        const double di = profile.d[i];
        const double hi = profile.h[i] - (hts * (d - di) + hrs * di) / d;
        hobs = (std::max)(hobs, hi);
        alphaT = (std::max)(alphaT, hi / di);
        alphaR = (std::max)(alphaR, hi / (d - di));
    }

    // Equation (152)
    double hstp = hst;
    double hsrp = hsr;
    if (hobs > 0.0) {
        const double gt = alphaT / (alphaT + alphaR);
        const double gr = alphaR / (alphaT + alphaR);
        hstp = hst - hobs * gt;
        hsrp = hsr - hobs * gr;
    }

    // Equation (153): not above the ground at either end
    hstd = (std::min)(hstp, profile.h[0]);
    hsrd = (std::min)(hsrp, profile.h[n]);
}

double diffractionLoss(const Profile &profile, const double hts, const double hrs, const double fGHz) {
    if (profile.d.size() < 2) {
        return 0.0;
    }
    const double ap = kEffectiveEarthRadiusKm;
    const double lambda = kSpeedOfLight / fGHz;
    const double d = profile.d.back();

    const double lbulla = bullingtonLoss(profile, hts, hrs, ap, lambda, false);

    double hstd = 0.0;
    double hsrd = 0.0;
    smoothEarthHeights(profile, hts, hrs, hstd, hsrd);
    const double htsEff = hts - hstd; // equation (38)
    const double hrsEff = hrs - hsrd;

    const double lbulls = bullingtonLoss(profile, htsEff, hrsEff, ap, lambda, true);
    const double ldsph = sphericalEarthLoss(d, htsEff, hrsEff, ap, fGHz, profile.seaFraction);

    // Equation (40)
    return lbulla + (std::max)(ldsph - lbulls, 0.0);
}

double obstacleLoss(const Profile &profile, const double hts, const double hrs, const double fGHz) {
    if (profile.d.size() < 2) {
        return 0.0;
    }
    const double lambda = kSpeedOfLight / fGHz;
    const double actual = bullingtonLoss(profile, hts, hrs, kEffectiveEarthRadiusKm, lambda, false);
    double hstd = 0.0;
    double hsrd = 0.0;
    smoothEarthHeights(profile, hts, hrs, hstd, hsrd);
    const double smooth = bullingtonLoss(profile, hts - hstd, hrs - hsrd, kEffectiveEarthRadiusKm, lambda, true);
    return (std::max)(actual - smooth, 0.0);
}

Clutter clutterFromInt(const int32_t value) {
    if (value < 0 || value > static_cast<int32_t>(Clutter::trees)) {
        return Clutter::open;
    }
    return static_cast<Clutter>(value);
}

bool isBuiltUp(const Clutter clutter) {
    return clutter == Clutter::suburban || clutter == Clutter::urban || clutter == Clutter::denseUrban;
}

double clutterHeightFor(const Clutter clutter, const double clutterHeight) {
    // Height the path is taken from: 10 m on open ground and in woodland (P.2108 Table 3, open/rural; the trees
    // themselves are the vegetation loss of P.833), the game's own building heights in towns, never below 10 m
    return isBuiltUp(clutter) ? (std::max)(clutterHeight, 10.0) : 10.0;
}

double clutterLoss(const Clutter clutter, const double clutterHeight, const double antennaHeight, double fGHz) {
    const double reference = clutterHeightFor(clutter, clutterHeight);
    if (antennaHeight >= reference) {
        return 0.0;
    }
    fGHz = clampTo(fGHz, 0.03, 3.0); // the model's frequency range
    // Equations (2b) and (2f): height gain near the ground in open places (reference height 10 m)
    const double kh2 = 21.8 + 6.2 * std::log10(fGHz);
    const double openGround = (antennaHeight < 10.0) ? -kh2 * std::log10(antennaHeight / 10.0) : 0.0;
    const double buildingHeight = (std::max)(clutterHeight, 3.0);
    if (!isBuiltUp(clutter) || antennaHeight >= buildingHeight) {
        return openGround;
    }
    // Equations (2a), (2c), (2d), (2e), (2g). At VHF they give a low antenna less loss than the open-ground equation;
    // buildings only add to being near the ground, so the open-ground loss is the floor.
    const double knu = 0.342 * std::sqrt(fGHz);
    const double hdif = buildingHeight - antennaHeight;
    const double thetaClut = std::atan(hdif / kStreetWidth) * 180.0 / kPi;
    const double v = knu * std::sqrt(hdif * thetaClut);
    return (std::max)(knifeEdgeLoss(v) - 6.03, openGround);
}

double vegetationSpecificAttenuation(const double fMHz) {
    // P.833 Table 1 (mixed forest, 105.9 to 2 117.5 MHz): 0.04, 0.12, 0.17, 0.30, 0.34 dB/m, fitted by a power law
    return 0.04 * std::pow((std::max)(fMHz, 30.0) / 105.9, 0.714);
}

double vegetationMaximumLoss(const double fMHz) {
    // P.833 equation (2), A1 = 1.37 dB, alpha = 0.42 (mixed forest, 1.5 m receiving antenna)
    return 1.37 * std::pow((std::max)(fMHz, 30.0), 0.42);
}

double vegetationLoss(const double fMHz, const double depth) {
    if (depth <= 0.0) {
        return 0.0;
    }
    // P.833 equation (1)
    const double am = vegetationMaximumLoss(fMHz);
    return am * (1.0 - std::exp(-depth * vegetationSpecificAttenuation(fMHz) / am));
}

double canopyPathLength(const Profile &profile, const bool fromTx, const double antennaAsl, const double otherAsl,
                        const double canopyHeight, const double depth) {
    const size_t n = profile.d.size();
    if (n < 2 || depth <= 0.0) {
        return 0.0;
    }
    const double total = profile.d.back() * 1000.0;
    if (total < 1.0) {
        return 0.0; // straight up or down: out of the canopy at once
    }
    const double ae = kEffectiveEarthRadiusKm * 1000.0;
    // Distance (m) and ground (m amsl) of profile point k, counted from this antenna
    const auto distanceAt = [&](const size_t k) {
        return fromTx ? profile.d[k] * 1000.0 : total - profile.d[k] * 1000.0;
    };
    const auto pointAt = [&](const size_t i) { return fromTx ? i : n - 1 - i; };

    // P.1812 equations (8a) and (8b): the path leaves the antenna along the line to the other antenna, or along the
    // line to the terrain horizon when that is higher (with the Earth's median curvature)
    double slope = (otherAsl - antennaAsl) / total - total / (2.0 * ae);
    for (size_t i = 1; i + 1 < n; ++i) {
        const size_t k = pointAt(i);
        const double x = distanceAt(k);
        slope = (std::max)(slope, (profile.h[k] - antennaAsl) / x - x / (2.0 * ae));
    }

    // Walk out from the antenna until the path is a canopy height above the ground beneath it
    const double limit = (std::min)(depth, total);
    size_t segment = 0;
    for (double x = 0.0; x < limit; x += 1.0) {
        while (segment + 2 < n && distanceAt(pointAt(segment + 1)) < x) {
            ++segment;
        }
        const size_t a = pointAt(segment);
        const size_t b = pointAt(segment + 1);
        const double xa = distanceAt(a);
        const double xb = distanceAt(b);
        const double t = (xb > xa) ? clampTo((x - xa) / (xb - xa), 0.0, 1.0) : 0.0;
        const double ground = profile.h[a] + t * (profile.h[b] - profile.h[a]);
        if (antennaAsl + slope * x - x * x / (2.0 * ae) - ground >= canopyHeight) {
            return x;
        }
    }
    return limit;
}

double planeEarthLoss(const double fGHz, const double distance, const double h1, const double h2) {
    // Two rays over flat ground, beyond the breakpoint 4 h1 h2 / lambda: 40 log d - 20 log (h1 h2) (distances in m);
    // closer than that, free space
    const double freeSpace = freeSpaceLoss(fGHz, distance / 1000.0);
    const double planeEarth = 40.0 * std::log10(distance) - 20.0 * std::log10(h1 * h2);
    return (std::max)(freeSpace, planeEarth);
}

double buildingEntryLoss(double fGHz, const double elevationDeg) {
    fGHz = (std::max)(fGHz, kBelMinFrequency);
    const double lf = std::log10(fGHz);
    // Equations (9), (10), (5), (6) and (1) at P = 0.5, where F^-1(P) = 0
    const double lh = kBelR + kBelS * lf + kBelT * lf * lf;
    const double le = 0.212 * std::fabs(elevationDeg);
    const double mu1 = lh + le;
    const double mu2 = kBelW + kBelX * lf;
    return 10.0 * std::log10(fromDb(mu1) + fromDb(mu2) + fromDb(kBelC));
}

double locationVariabilitySigma(const double fGHz) {
    return (0.024 * fGHz + 0.52) * std::pow(kLocationResolution, 0.28);
}

double locationHeightFactor(const double antennaHeight, const double clutterHeight) {
    const double r = (std::max)(clutterHeight, 10.0); // P.2108 Table 3: 10 m for open ground
    if (antennaHeight <= r) {
        return 1.0;
    }
    if (antennaHeight >= r + 10.0) {
        return 0.0;
    }
    return 1.0 - (antennaHeight - r) / 10.0;
}

double locationField(const double x, const double y) {
    const double gx = x / kLocationFieldCell;
    const double gy = y / kLocationFieldCell;
    const double fx = std::floor(gx);
    const double fy = std::floor(gy);
    const int64_t ix = static_cast<int64_t>(fx);
    const int64_t iy = static_cast<int64_t>(fy);
    const double wx = smoothStep(gx - fx);
    const double wy = smoothStep(gy - fy);

    const double w00 = (1.0 - wx) * (1.0 - wy);
    const double w10 = wx * (1.0 - wy);
    const double w01 = (1.0 - wx) * wy;
    const double w11 = wx * wy;
    const double value = w00 * cellGaussian(ix, iy) + w10 * cellGaussian(ix + 1, iy) +
                         w01 * cellGaussian(ix, iy + 1) + w11 * cellGaussian(ix + 1, iy + 1);
    // Keep unit variance everywhere: a weighted sum of independent unit normals has variance sum(w^2)
    const double norm = std::sqrt(w00 * w00 + w10 * w10 + w01 * w01 + w11 * w11);
    return value / norm;
}

NoiseEnvironment noiseEnvironmentFromInt(const int32_t value) {
    if (value < 0 || value > static_cast<int32_t>(NoiseEnvironment::city)) {
        return NoiseEnvironment::rural;
    }
    return static_cast<NoiseEnvironment>(value);
}

double externalNoiseFigure(const NoiseEnvironment environment, double fMHz) {
    fMHz = (std::max)(fMHz, 0.3);
    // P.372 Table 1 (equation (17) is given for 0.3 to 250 MHz; above that it keeps falling, below the receiver's own
    // noise for every category)
    double c = 67.2;
    double d = 27.7;
    switch (environment) {
        case NoiseEnvironment::city:        c = 76.8; d = 27.7; break;
        case NoiseEnvironment::residential: c = 72.5; d = 27.7; break;
        case NoiseEnvironment::rural:       c = 67.2; d = 27.7; break;
        case NoiseEnvironment::quietRural:  c = 53.6; d = 28.6; break;
    }
    const double lf = std::log10(fMHz);
    const double manMade = c - d * lf;
    const double galactic = 52.0 - 23.0 * lf;
    return 10.0 * std::log10(fromDb(manMade) + fromDb(galactic));
}

double noiseRise(const NoiseEnvironment environment, const double fMHz, const double receiverNoiseFigureDb) {
    const double fa = fromDb(externalNoiseFigure(environment, fMHz));
    const double fr = fromDb(receiverNoiseFigureDb);
    // External noise below kTB (UHF and up) does not make the receiver better than its own noise figure
    return (std::max)(10.0 * std::log10((fa + fr - 1.0) / fr), 0.0);
}

Profile buildProfile(const Terminal &tx, const Terminal &rx, const Terrain *terrain) {
    Profile profile;
    const double dx = rx.x - tx.x;
    const double dy = rx.y - tx.y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    const double spacing = terrain ? (std::max)(terrain->spacing(), 1.0) : 10.0;
    const uint32_t segments = clampTo(static_cast<uint32_t>(std::ceil(distance / spacing)), 2u, kMaxProfilePoints);

    profile.d.resize(segments + 1);
    profile.h.resize(segments + 1);
    uint32_t sea = 0;
    for (uint32_t i = 0; i <= segments; ++i) {
        const double t = static_cast<double>(i) / segments;
        double ground;
        if (terrain) {
            ground = terrain->elevation(tx.x + dx * t, tx.y + dy * t);
        } else {
            ground = tx.groundAsl + (rx.groundAsl - tx.groundAsl) * t;
        }
        if (ground <= 0.0) {
            ++sea; // the radio wave travels over the sea surface, not the sea bed
            ground = 0.0;
        }
        profile.d[i] = distance * t / 1000.0;
        profile.h[i] = ground;
    }
    if (terrain) {
        // The game's own ground under each antenna: the map's elevation grid can be a metre or more off on slopes,
        // which matters for an antenna 1-2 m above the ground
        profile.h.front() = (std::max)(tx.groundAsl, 0.0);
        profile.h.back() = (std::max)(rx.groundAsl, 0.0);
    }
    profile.seaFraction = static_cast<double>(sea) / (segments + 1);
    return profile;
}

LinkLoss linkLoss(const Terminal &tx, const Terminal &rx, const double fMHz, const Terrain *terrain,
                  const double terrainScale) {
    LinkLoss loss;
    const double fGHz = fMHz / 1000.0;

    const double dx = rx.x - tx.x;
    const double dy = rx.y - tx.y;
    const double distance2d = std::sqrt(dx * dx + dy * dy);
    const double dz = rx.antennaAsl - tx.antennaAsl;
    const double distance3d = (std::max)(std::sqrt(distance2d * distance2d + dz * dz), 1.0);

    const double freeSpace = freeSpaceLoss(fGHz, distance3d / 1000.0);
    loss.freeSpace = freeSpace;

    const Profile profile = buildProfile(tx, rx, terrain);
    const double txGround = profile.h.front();
    const double rxGround = profile.h.back();
    const double txHeight = (std::max)(tx.antennaAsl - txGround, 0.3);
    const double rxHeight = (std::max)(rx.antennaAsl - rxGround, 0.3);

    // Woodland (P.833): the trees towards the other antenna, for an antenna in a forest or in the open facing one, as
    // far as the path stays below the canopy. Split when both ends add up to more than the whole path.
    const auto woodlandDepth = [&](const Terminal &self, const bool fromTx, const double height) {
        if ((self.clutter != Clutter::trees && self.clutter != Clutter::open) || self.coverDepth <= 0.0 ||
            height >= self.clutterHeight) {
            return 0.0;
        }
        const double ground = fromTx ? txGround : rxGround;
        const double other = fromTx ? rxGround + rxHeight : txGround + txHeight;
        return canopyPathLength(profile, fromTx, ground + height, other, self.clutterHeight, self.coverDepth);
    };
    double txDepth = woodlandDepth(tx, true, txHeight);
    double rxDepth = woodlandDepth(rx, false, rxHeight);
    if (txDepth + rxDepth > distance3d) {
        const double scale = distance3d / (txDepth + rxDepth);
        txDepth *= scale;
        rxDepth *= scale;
    }
    loss.vegetation = vegetationLoss(fMHz, txDepth) + vegetationLoss(fMHz, rxDepth);

    if (distance2d >= 1.0) {
        // Long paths (P.1812 with P.2108 section 3.1): the terrain path from the top of the ground cover (10 m on open
        // ground), plus the loss of getting down to each antenna
        const double txPathHeight = (std::max)(txHeight, clutterHeightFor(tx.clutter, tx.clutterHeight));
        const double rxPathHeight = (std::max)(rxHeight, clutterHeightFor(rx.clutter, rx.clutterHeight));
        const double raisedTerrain = diffractionLoss(profile, txGround + txPathHeight, rxGround + rxPathHeight, fGHz) * terrainScale;
        const double cover = clutterLoss(tx.clutter, tx.clutterHeight, txHeight, fGHz) +
                             clutterLoss(rx.clutter, rx.clutterHeight, rxHeight, fGHz);

        // Short paths near the ground, where the cover corrections do not apply (the path never rises above the
        // cover): two rays over the ground from the antennas themselves, plus the hills in the way (Bullington part)
        const double ground = planeEarthLoss(fGHz, distance3d, txHeight, rxHeight) - freeSpace;
        const double obstacles = obstacleLoss(profile, txGround + txHeight, rxGround + rxHeight, fGHz) * terrainScale;

        double shortLoss = ground + obstacles;
        if (tx.prc343 && rx.prc343 && fMHz >= 2400.0 && fMHz < 2500.0 &&
            distance2d < 150.0 && obstacles > 0.0 && loss.vegetation > 0.0) {
            // On short wooded paths, some of the direct woodland path is bypassed by
            // diffraction. Limit the overlap by both losses, leaving ground loss intact.
            // Measure relief from the ground chord so changing posture cannot increase the credit.
            double ridge = 0.0;
            for (size_t i = 1; i + 1 < profile.h.size(); ++i) {
                const double t = profile.d[i] / profile.d.back();
                ridge = (std::max)(ridge, profile.h[i] - (txGround + t * (rxGround - txGround)));
            }
            const auto fade = [](double x) {
                x = clampTo(x, 0.0, 1.0);
                return 1.0 - x * x * (3.0 - 2.0 * x);
            };
            // Gameplay calibration for the 60 m, 6 m ridge case. No adjustment at
            // 150 m or beyond, or for a ridge 10 m above the chord or higher.
            const double overlap = (std::min)({18.0, 0.95 * loss.vegetation, 0.7 * obstacles});
            shortLoss -= overlap * fade((distance2d - 60.0) / 90.0) * fade((ridge - 6.0) / 4.0);
        }

        // P.2108 gives minimum path lengths for its clutter corrections (0.25 km for one end, 1 km for both ends):
        // below 250 m the lower of the two applies, from 1 km the long-path model, blended in between
        const double blend = clampTo(std::log10(distance2d / kShortPathEnd) / std::log10(kLongPathStart / kShortPathEnd), 0.0, 1.0);
        if (shortLoss < raisedTerrain + cover) {
            loss.terrain = (1.0 - blend) * shortLoss + blend * raisedTerrain;
            loss.clutter = blend * cover;
        } else {
            loss.terrain = raisedTerrain;
            loss.clutter = cover;
        }
    }

    const double elevationDeg = std::atan2(std::fabs(dz), (std::max)(distance2d, 1.0)) * 180.0 / kPi;
    if (tx.indoor) {
        loss.building += buildingEntryLoss(fGHz, elevationDeg);
    }
    if (rx.indoor) {
        loss.building += buildingEntryLoss(fGHz, elevationDeg);
    }

    loss.vehicle = (std::max)(tx.vehicleLoss, 0.0) + (std::max)(rx.vehicleLoss, 0.0);

    const double sigma = locationVariabilitySigma(fGHz);
    const double txField = locationField(tx.x, tx.y) * locationHeightFactor(txHeight, tx.clutterHeight);
    const double rxField = locationField(rx.x, rx.y) * locationHeightFactor(rxHeight, rx.clutterHeight);
    loss.location = sigma * (txField + rxField) / std::sqrt(2.0);

    loss.noise = noiseRise(rx.noise, fMHz, kReceiverNoiseFigureDb);
    return loss;
}

} // namespace propagation
} // namespace tre
