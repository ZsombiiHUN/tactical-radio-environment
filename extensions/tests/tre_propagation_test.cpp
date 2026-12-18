// Checks of TRE's radio propagation model (extensions/src/ACRE2Arma/signal/models/propagation_core.cpp) against
// values worked out by hand from the ITU-R Recommendations it implements, plus a range table for every radio.
//
// Usage: tre_propagation_test            run the checks (exit code = number of failures)
//        tre_propagation_test ranges     also print the range table
//        tre_propagation_test arsenal    also print the ranges the arsenal shows, one "arsenal ..." line per radio
//                                        (read by tools/radio_stats_checker.py)

#include "propagation_core.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

using namespace tre::propagation;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(const bool ok, const char *what, const double value) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAIL  %s (value %.3f)\n", what, value);
    } else {
        std::printf("ok    %s (%.3f)\n", what, value);
    }
}

void near(const double value, const double expected, const double tolerance, const char *what) {
    check(std::fabs(value - expected) <= tolerance, what, value);
}

// Terrain from a function, for synthetic hills
class FunctionTerrain : public Terrain {
public:
    explicit FunctionTerrain(std::function<double(double, double)> f, double spacing = 7.5) : m_f(std::move(f)), m_spacing(spacing) {}
    double elevation(double x, double y) const override { return m_f(x, y); }
    double spacing() const override { return m_spacing; }
private:
    std::function<double(double, double)> m_f;
    double m_spacing;
};

Terminal at(const double x, const double ground, const double height) {
    Terminal t;
    t.x = x;
    t.y = 0.0;
    t.groundAsl = ground;
    t.antennaAsl = ground + height;
    return t;
}

double withoutLocation(const LinkLoss &loss) {
    return loss.total() - loss.location;
}

struct Radio {
    const char *name;
    const char *className;  // CfgWeapons class, for the arsenal ranges
    double fMHz;
    double powerMw;
    double gainDbi;        // antenna gain at the horizon from the radio's .aba file
    double sensitivityMin; // CfgAcreComponents sensitivityMin
    double antennaLength;  // m
};

// Received level (dBm) as the game sees it: transmitter power, both antennas' gains and 3 dB internal losses each,
// the path, and the receiver's noise rise
double received(const Radio &radio, const Terminal &tx, const Terminal &rx, const Terrain *terrain) {
    const double powerDbm = 10.0 * std::log10(radio.powerMw);
    const LinkLoss loss = linkLoss(tx, rx, radio.fMHz, terrain, 1.0);
    return powerDbm + 2.0 * (radio.gainDbi - kGroundImageGainDb) - 6.0 - withoutLocation(loss);
}

// Largest distance (m) at which the received level stays above a threshold
double rangeTo(const Radio &radio, const double threshold, const double height, const Clutter clutter, const double clutterHeight,
               const NoiseEnvironment noise, const bool indoor = false, const double depth = 0.0) {
    double last = 0.0;
    for (double d = 25.0; d <= 60000.0; d *= 1.02) {
        Terminal tx = at(0.0, 50.0, height);
        Terminal rx = at(d, 50.0, height);
        tx.clutter = rx.clutter = clutter;
        tx.clutterHeight = rx.clutterHeight = clutterHeight;
        tx.coverDepth = rx.coverDepth = depth;
        rx.noise = tx.noise = noise;
        rx.indoor = indoor;
        if (received(radio, tx, rx, nullptr) >= threshold) {
            last = d;
        } else {
            break;
        }
    }
    return last;
}

void checks() {
    // P.452 equation (13): J(0) = 6.03 dB (the 6.03 in P.2108 equation (2a)), J(-0.78) ~ 0, J(1) = 13.92 dB
    near(knifeEdgeLoss(0.0), 6.03, 0.01, "J(0) = 6.03 dB");
    near(knifeEdgeLoss(-0.78), 0.0, 0.05, "J(-0.78) ~ 0 dB");
    near(knifeEdgeLoss(1.0), 13.92, 0.02, "J(1) = 13.92 dB");
    near(knifeEdgeLoss(-2.0), 0.0, 1e-9, "J(v < -0.78) = 0");

    // Free space: 92.4 + 20 log f(GHz) + 20 log d(km)
    near(freeSpaceLoss(1.0, 1.0), 92.4, 1e-9, "free space 1 GHz 1 km");
    near(freeSpaceLoss(0.05, 5.0), 92.4 + 20.0 * std::log10(0.05) + 20.0 * std::log10(5.0), 1e-9, "free space 50 MHz 5 km");

    // Masts well clear of a flat Earth over a short path: no diffraction loss
    {
        const Terminal tx = at(0.0, 0.0, 200.0);
        const Terminal rx = at(3000.0, 0.0, 200.0);
        const LinkLoss loss = linkLoss(tx, rx, 300.0, nullptr, 1.0);
        near(loss.terrain, 0.0, 0.1, "200 m masts 3 km apart: no terrain loss");
    }

    // A thin 100 m ridge halfway along a 10 km path at 60 MHz with 2 m antennas: the knife-edge loss of the ridge,
    // v = h sqrt(2 d / (lambda d1 d2)), plus the Bullington correction, plus some ground loss
    {
        const FunctionTerrain ridge([](double x, double) { return std::fabs(x - 5000.0) < 4.0 ? 100.0 : 0.0; }, 7.5);
        const Terminal tx = at(0.0, 0.0, 2.0);
        const Terminal rx = at(10000.0, 0.0, 2.0);
        const double lambda = 0.299792458 / 0.06;
        const double v = 98.0 * std::sqrt(2.0 * 10000.0 / (lambda * 5000.0 * 5000.0));
        const double j = knifeEdgeLoss(v);
        const double bullington = j + (1.0 - std::exp(-j / 6.0)) * (10.0 + 0.02 * 10.0);
        const LinkLoss loss = linkLoss(tx, rx, 60.0, &ridge, 1.0);
        check(loss.terrain >= bullington - 1.0, "ridge loss at least the Bullington knife-edge loss", loss.terrain);
        check(loss.terrain <= bullington + 25.0, "ridge loss not far above it", loss.terrain);

        const Terminal low = at(10000.0, 0.0, 2.0);
        const Terminal open = at(0.0, 0.0, 2.0);
        const double flat = linkLoss(open, low, 60.0, nullptr, 1.0).terrain;
        check(loss.terrain > flat + 10.0, "ridge costs more than 10 dB over flat ground", loss.terrain - flat);
    }

    // Reciprocity: swapping the ends changes the path loss little (P.452 is close to reciprocal)
    {
        const FunctionTerrain hills([](double x, double y) {
            return 120.0 + 60.0 * std::sin(x / 900.0) + 35.0 * std::cos(x / 370.0 + y / 500.0) + 12.0 * std::sin(x / 97.0);
        });
        Terminal a = at(0.0, 0.0, 2.0);
        Terminal b = at(8000.0, 0.0, 2.0);
        a.antennaAsl = hills.elevation(a.x, a.y) + 2.0;
        b.antennaAsl = hills.elevation(b.x, b.y) + 8.0;
        const double ab = linkLoss(a, b, 55.0, &hills, 1.0).terrain;
        const double ba = linkLoss(b, a, 55.0, &hills, 1.0).terrain;
        near(ab - ba, 0.0, 1.0, "hilly path loss is reciprocal within 1 dB");
        check(ab > 0.0, "hilly path has terrain loss", ab);
    }

    // Monotonic: more distance, more loss; a higher antenna, less loss
    {
        double previous = -1.0;
        bool increasing = true;
        for (double d = 100.0; d <= 30000.0; d *= 1.25) {
            const double total = withoutLocation(linkLoss(at(0.0, 0.0, 2.0), at(d, 0.0, 2.0), 50.0, nullptr, 1.0));
            if (total < previous) {
                increasing = false;
            }
            previous = total;
        }
        check(increasing, "loss over flat land grows with distance", previous);

        const double low = withoutLocation(linkLoss(at(0.0, 0.0, 1.0), at(8000.0, 0.0, 1.0), 50.0, nullptr, 1.0));
        const double high = withoutLocation(linkLoss(at(0.0, 0.0, 1.0), at(8000.0, 0.0, 20.0), 50.0, nullptr, 1.0));
        check(high < low - 6.0, "a 20 m antenna beats a 1 m antenna by more than 6 dB at 8 km", low - high);
    }

    // Low antennas over flat land lose more than free space (ground effect), and the sea is kinder than land at VHF
    {
        const LinkLoss land = linkLoss(at(0.0, 10.0, 2.0), at(5000.0, 10.0, 2.0), 50.0, nullptr, 1.0);
        check(land.terrain > 10.0, "2 m antennas 5 km apart over land: ground loss above 10 dB", land.terrain);
        const FunctionTerrain sea([](double, double) { return -20.0; });
        Terminal a = at(0.0, -20.0, 2.0);
        Terminal b = at(5000.0, -20.0, 2.0);
        a.antennaAsl = b.antennaAsl = 2.0; // on the water
        const LinkLoss water = linkLoss(a, b, 50.0, &sea, 1.0);
        check(water.terrain < land.terrain, "the same path over the sea loses less", land.terrain - water.terrain);
    }

    // P.2108 equation (2a), worked by hand: 15 m buildings, antenna at 1.5 m
    {
        near(clutterLoss(Clutter::urban, 15.0, 1.5, 2.4), 26.9, 0.3, "P.2108 (2a) 15 m buildings at 2.4 GHz");
        near(clutterLoss(Clutter::urban, 15.0, 1.5, 0.05), (21.8 + 6.2 * std::log10(0.05)) * -std::log10(0.15), 0.01,
             "P.2108 (2a) at 50 MHz (10.5 dB) is below open ground there, which is the floor");
        check(clutterLoss(Clutter::urban, 3.0, 2.0, 0.06) >= clutterLoss(Clutter::open, 0.0, 2.0, 0.06),
              "low buildings never lose less than open ground", clutterLoss(Clutter::urban, 3.0, 2.0, 0.06));
        near(clutterLoss(Clutter::urban, 10.0, 12.0, 0.05), 0.0, 1e-9, "antenna above the clutter: no loss");
        near(clutterLoss(Clutter::open, 0.0, 1.0, 0.05), (21.8 + 6.2 * std::log10(0.05)) * 1.0, 0.01, "P.2108 (2b) open ground, 1 m antenna, 50 MHz");
    }

    // P.833 woodland: Table 1 values and equation (1)
    {
        near(vegetationMaximumLoss(105.9), 9.4, 0.5, "P.833 Am at 105.9 MHz (Table 1: 9.4 dB)");
        near(vegetationSpecificAttenuation(466.475), 0.12, 0.01, "P.833 gamma at 466 MHz (Table 1: 0.12 dB/m)");
        near(vegetationSpecificAttenuation(1852.2), 0.30, 0.02, "P.833 gamma at 1852 MHz (Table 1: 0.30 dB/m)");
        near(vegetationLoss(2440.0, 25.0), 8.3, 0.2, "P.833 25 m of woodland at 2.44 GHz");
        near(vegetationLoss(59.0, 1000.0), vegetationMaximumLoss(59.0), 0.5, "P.833 deep woodland saturates at Am");
        check(vegetationLoss(2440.0, 100.0) > vegetationLoss(59.0, 100.0) + 15.0, "woodland hurts 2.4 GHz far more than VHF",
              vegetationLoss(2440.0, 100.0) - vegetationLoss(59.0, 100.0));
    }

    // Short paths near the ground: two prone soldiers 30 m apart lose about the plane-earth loss
    {
        const Terminal a = at(0.0, 50.0, 0.4);
        const Terminal b = at(30.0, 50.0, 0.4);
        const LinkLoss loss = linkLoss(a, b, 2440.0, nullptr, 1.0);
        near(withoutLocation(loss) - loss.noise, planeEarthLoss(2.44, 30.0, 0.4, 0.4), 0.5, "30 m prone: plane-earth loss");
    }

    // P.2109 median, traditional building, horizontal path
    {
        near(buildingEntryLoss(0.08, 0.0), 14.35, 0.1, "P.2109 traditional at 80 MHz");
        near(buildingEntryLoss(2.4, 0.0), 15.2, 0.2, "P.2109 traditional at 2.4 GHz");
        check(buildingEntryLoss(0.5, 30.0) > buildingEntryLoss(0.5, 0.0), "steeper paths lose more at the facade", 0.0);
    }

    // P.372: rural man-made noise at 50 MHz is 20.1 dB above kTB, with an 8 dB receiver about 12 dB of rise
    {
        near(externalNoiseFigure(NoiseEnvironment::rural, 50.0), 20.8, 0.3, "P.372 rural + galactic at 50 MHz");
        near(noiseRise(NoiseEnvironment::rural, 50.0, 8.0), 12.9, 0.4, "noise rise rural 50 MHz");
        check(noiseRise(NoiseEnvironment::city, 50.0, 8.0) > noiseRise(NoiseEnvironment::rural, 50.0, 8.0) + 8.0,
              "a city is much noisier than the countryside", noiseRise(NoiseEnvironment::city, 50.0, 8.0));
        check(noiseRise(NoiseEnvironment::rural, 2400.0, 8.0) < 0.1, "no noise rise at 2.4 GHz", noiseRise(NoiseEnvironment::rural, 2400.0, 8.0));
    }

    // A receiver in town (buildings around, city noise) is worse off than the same receiver on open ground
    {
        const Terminal tx = at(0.0, 50.0, 2.4);
        const Terminal open = at(3000.0, 50.0, 2.4);
        Terminal town = open;
        town.clutter = Clutter::urban;
        town.clutterHeight = 10.0;
        town.noise = NoiseEnvironment::city;
        const LinkLoss a = linkLoss(tx, open, 59.4, nullptr, 1.0);
        const LinkLoss b = linkLoss(tx, town, 59.4, nullptr, 1.0);
        std::printf("  open: clutter %.1f noise %.1f location %.1f total %.1f | town: clutter %.1f noise %.1f location %.1f total %.1f\n",
                    a.clutter, a.noise, a.location, a.total(), b.clutter, b.noise, b.location, b.total());
        check(b.total() > a.total() + 3.0, "a receiver in town loses more than on open ground", b.total() - a.total());
    }

    // P.1812 equation (64), wa = 100 m: about 1.9 dB at 50 MHz
    near(locationVariabilitySigma(0.05), 1.89, 0.02, "P.1812 location variability sigma at 50 MHz");

    // The location field: zero mean, unit variance, smooth from step to step
    {
        double sum = 0.0;
        double sumSquares = 0.0;
        double maxStep = 0.0;
        int count = 0;
        for (int i = 0; i < 400; ++i) {
            for (int j = 0; j < 100; ++j) {
                const double x = i * 13.7;
                const double y = j * 29.3 + 5000.0;
                const double v = locationField(x, y);
                sum += v;
                sumSquares += v * v;
                ++count;
                maxStep = (std::max)(maxStep, std::fabs(locationField(x + 1.0, y) - v));
            }
        }
        const double mean = sum / count;
        const double variance = sumSquares / count - mean * mean;
        near(mean, 0.0, 0.05, "location field mean");
        near(variance, 1.0, 0.1, "location field variance");
        check(maxStep < 0.7, "location field changes smoothly over 1 m", maxStep);
        near(locationField(123.0, 456.0), locationField(123.0, 456.0), 0.0, "location field is deterministic");
    }
}

// Each radio at its default (first preset) power, on a frequency in its band. Checked against the radio's config by
// tools/radio_stats_checker.py.
const Radio kRadios[] = {
    {"AN/PRC-343 (2.4 GHz, 100 mW)",   "ACRE_PRC343",  2440.0,   100.0, 6.8, -110.0, 0.06},
    {"AN/PRC-152 (VHF 59 MHz, 5 W)",   "ACRE_PRC152",    59.4,  5000.0, 4.9, -118.0, 1.0},
    {"AN/PRC-163 (VHF 59 MHz, 5 W)",   "ACRE_PRC163",    59.4,  5000.0, 4.9, -118.0, 1.0},
    {"AN/PRC-148 (VHF 59 MHz, 5 W)",   "ACRE_PRC148",    59.4,  5000.0, 5.0, -116.0, 1.2},
    {"AN/PRC-117F (VHF 59 MHz, 20 W)", "ACRE_PRC117F",   59.4, 20000.0, 5.0, -118.0, 1.2},
    {"AN/PRC-77 (VHF 41 MHz, 3.5 W)",  "ACRE_PRC77",     41.2,  3500.0, 7.1, -118.0, 2.88},
    {"SEM 52 SL (VHF 50 MHz, 1 W)",    "ACRE_SEM52SL",   50.0,  1000.0, 4.8, -117.0, 0.9},
    {"SEM 70 (VHF 50 MHz, 4 W)",       "ACRE_SEM70",     50.0,  4000.0, 4.9, -117.0, 1.03},
    {"BF-888S (UHF 450 MHz, 5 W)",     "ACRE_BF888S",   450.0,  5000.0, 5.5, -116.0, 0.2},
};

// Signal quality (0 at sensitivityMin, 1 at sensitivityMax, 30 dB above) down to which speech stays clear: digital
// voice is clean down to about 0.34 (extensions/src/ACRE2Core/RadioVoice.cpp), analog FM is readable through the hiss
constexpr double kClearQuality = 0.34;
constexpr double kSensitivitySpan = 30.0; // sensitivityMax - sensitivityMin

void shortWoodlandChecks() {
    Radio radio = kRadios[0];
    radio.fMHz = 2400.0;
    double higherAntenna = 0.0;
    for (double height : {1.46, 0.96, 0.398}) {
        auto tx = at(0.0, 50.0, height);
        auto rx = at(60.0, 50.0, height);
        tx.prc343 = rx.prc343 = true;
        tx.clutter = rx.clutter = Clutter::trees;
        tx.clutterHeight = rx.clutterHeight = 15.0;
        tx.coverDepth = rx.coverDepth = 150.0;
        double previous = 0.0;
        for (double peak : {0.0, 2.0, 4.0, 6.0, 15.0}) {
            const FunctionTerrain hill([peak](double x, double) {
                return 50.0 + peak * (1.0 - std::fabs(x / 30.0 - 1.0));
            }, 5.0);
            const double level = received(radio, tx, rx, &hill);
            check(level < previous, "higher wooded ridge reduces PRC-343 signal", level);
            near(level, received(radio, rx, tx, &hill), 0.001, "wooded ridge is reciprocal");
            if (peak == 6.0) {
                check(level < higherAntenna, "lower antenna loses signal behind a 6 m wooded ridge", level);
                higherAntenna = level;
            }
            if (peak <= 6.0) {
                check(level > radio.sensitivityMin + kClearQuality * kSensitivitySpan,
                      "60 m PRC-343 remains clear before location variation", level);
            }
            auto other = rx;
            other.prc343 = false;
            const double original = received(radio, tx, other, &hill);
            check(level >= original - 1e-6 && level <= original + 18.000001,
                  "woodland correction never exceeds 18 dB", level - original);
            if (peak == 0.0 || peak >= 10.0) {
                near(level, original, 0.001, "flat ground and large ridges retain the original loss");
            }
            if (peak == 6.0) {
                for (const auto &otherRadio : kRadios) {
                    if (otherRadio.fMHz < 2400.0) {
                        near(received(otherRadio, tx, rx, &hill), received(otherRadio, tx, other, &hill),
                             0.001, "other radio bands keep their original terrain loss");
                    }
                }
                near(linkLoss(tx, rx, radio.fMHz, &hill, 0.0).total(), linkLoss(tx, other, radio.fMHz, &hill, 0.0).total(),
                     0.001, "terrain disabled removes woodland overlap");
            }
            previous = level;
        }
    }
}

// Woodland geometry: the trees count only while the path is below the canopy, and an antenna in the open counts the
// trees it faces
void woodlandGeometryChecks() {
    const auto wooded = [](Terminal t, const Clutter clutter, const double depth) {
        t.clutter = clutter;
        t.clutterHeight = 15.0;
        t.coverDepth = depth;
        return t;
    };
    const auto depthFrom = [](const Terminal &tx, const Terminal &rx, const Terrain *terrain) {
        const Profile profile = buildProfile(tx, rx, terrain);
        return canopyPathLength(profile, true, tx.antennaAsl, rx.antennaAsl, tx.clutterHeight, tx.coverDepth);
    };
    {
        // Flat ground, both soldiers standing: the path never rises above 15 m trees within 150 m
        const Terminal tx = wooded(at(0.0, 50.0, 1.5), Clutter::trees, 150.0);
        const Terminal rx = at(300.0, 50.0, 1.5);
        near(depthFrom(tx, rx, nullptr), 150.0, 1e-9, "level path stays in the trees for the whole depth");
    }
    {
        // A helicopter 300 m up and 300 m away: 45 degrees, out of 15 m trees after 13.5 m
        const Terminal tx = wooded(at(0.0, 50.0, 1.5), Clutter::trees, 240.0);
        const Terminal rx = at(300.0, 50.0, 300.0);
        near(depthFrom(tx, rx, nullptr), 14.0, 1.0, "path to an aircraft leaves the canopy at once");
        const double helicopter = linkLoss(tx, rx, 2400.0, nullptr, 1.0).vegetation;
        Terminal level = rx;
        level.antennaAsl = 51.5;
        const double ground = linkLoss(tx, level, 2400.0, nullptr, 1.0).vegetation;
        check(helicopter < 0.5 * ground, "aircraft overhead loses far less to the trees than a soldier", helicopter);
    }
    {
        // Above the canopy: no woodland at all
        const Terminal tx = wooded(at(0.0, 50.0, 20.0), Clutter::trees, 240.0);
        const Terminal rx = at(300.0, 50.0, 1.5);
        near(linkLoss(tx, rx, 2400.0, nullptr, 1.0).vegetation, 0.0, 1e-9, "antenna above the canopy has no woodland loss");
    }
    {
        // A hilltop antenna in trees facing a valley: the ground drops away 30 m in 100 m, so the path clears the trees
        const FunctionTerrain slope([](double x, double) { return 100.0 - 0.3 * (std::min)(x, 300.0); }, 5.0);
        const Terminal tx = wooded(at(0.0, 100.0, 1.5), Clutter::trees, 240.0);
        const Terminal rx = at(600.0, 10.0, 1.5);
        const double d = depthFrom(tx, rx, &slope);
        check(d > 20.0 && d < 100.0, "downhill path leaves the canopy where the ground falls away", d);
    }
    {
        // A hill 40 m high 150 m in front: the path climbs to clear it and leaves the trees early
        const FunctionTerrain hill([](double x, double) { return 50.0 + 40.0 * (std::max)(0.0, 1.0 - std::fabs(x - 150.0) / 30.0); }, 5.0);
        const Terminal tx = wooded(at(0.0, 50.0, 1.5), Clutter::trees, 240.0);
        const Terminal rx = at(1000.0, 50.0, 1.5);
        const double d = depthFrom(tx, rx, &hill);
        check(d > 30.0 && d < 120.0, "path over a hill in front leaves the canopy early", d);
    }
    {
        // A soldier in the open facing a forest: the trees ahead count, and nothing without them
        const Terminal open = wooded(at(0.0, 50.0, 1.5), Clutter::open, 60.0);
        Terminal bare = open;
        bare.coverDepth = 0.0;
        const Terminal rx = at(300.0, 50.0, 1.5);
        const double facing = linkLoss(open, rx, 2400.0, nullptr, 1.0).vegetation;
        near(facing, vegetationLoss(2400.0, 60.0), 1e-6, "antenna in the open counts the forest it faces");
        near(linkLoss(bare, rx, 2400.0, nullptr, 1.0).vegetation, 0.0, 1e-9, "open ground with no trees ahead has no woodland loss");
        Terminal town = open;
        town.clutter = Clutter::urban;
        near(linkLoss(town, rx, 2400.0, nullptr, 1.0).vegetation, 0.0, 1e-9, "built-up places never use the woodland depth");
    }
    {
        // Reciprocal with different heights and terrain at both ends
        const FunctionTerrain slope([](double x, double) { return 100.0 - 0.1 * x; }, 5.0);
        const Terminal a = wooded(at(0.0, 100.0, 1.5), Clutter::trees, 200.0);
        const Terminal b = wooded(at(400.0, 60.0, 4.0), Clutter::open, 50.0);
        near(linkLoss(a, b, 2400.0, &slope, 1.0).vegetation, linkLoss(b, a, 2400.0, &slope, 1.0).vegetation, 1e-9,
             "woodland loss is reciprocal with the angle limit");
    }
}

void ranges() {
    std::printf("\nRange (km) to the receiver's sensitivity limit, flat ground, both soldiers alike, no location variability\n");
    std::printf("forest: both 150 m deep in 15 m woodland; town: 10 m buildings, residential noise; indoors: receiver inside\n");
    std::printf("%-34s %8s %8s %8s %8s %8s %8s\n", "radio", "stand", "prone", "forest", "town", "indoors", "q=0.34");
    for (const Radio &radio : kRadios) {
        const double standing = 1.4 + radio.antennaLength;
        const double prone = 0.35 + radio.antennaLength * 0.8;
        const double span = kSensitivitySpan;
        std::printf("%-34s %8.2f %8.2f %8.2f %8.2f %8.2f %8.2f\n", radio.name,
                    rangeTo(radio, radio.sensitivityMin, standing, Clutter::open, 0.0, NoiseEnvironment::rural) / 1000.0,
                    rangeTo(radio, radio.sensitivityMin, prone, Clutter::open, 0.0, NoiseEnvironment::rural) / 1000.0,
                    rangeTo(radio, radio.sensitivityMin, standing, Clutter::trees, 15.0, NoiseEnvironment::rural, false, 150.0) / 1000.0,
                    rangeTo(radio, radio.sensitivityMin, standing, Clutter::urban, 10.0, NoiseEnvironment::residential) / 1000.0,
                    rangeTo(radio, radio.sensitivityMin, standing, Clutter::urban, 10.0, NoiseEnvironment::residential, true) / 1000.0,
                    rangeTo(radio, radio.sensitivityMin + kClearQuality * span, standing, Clutter::open, 0.0, NoiseEnvironment::rural) / 1000.0);
    }

    // Loss breakdown of one example link
    const Radio &radio = kRadios[1];
    Terminal tx = at(0.0, 50.0, 2.4);
    Terminal rx = at(5000.0, 50.0, 2.4);
    const LinkLoss loss = linkLoss(tx, rx, radio.fMHz, nullptr, 1.0);
    std::printf("\nPRC-152 5 km flat rural: free space %.1f, terrain/ground %.1f, clutter %.1f, building %.1f, noise rise %.1f, location %.1f dB\n",
                loss.freeSpace, loss.terrain, loss.clutter, loss.building, loss.noise, loss.location);
}

// The ranges the arsenal shows (CfgWeapons tre_arsenalStats_range[]): a standing soldier talking to another on flat
// ground, in the open (rural noise) and in town (10 m buildings at both ends, residential noise), to clear speech and to
// the sensitivity limit. Metres, as "arsenal <class> <open clear> <open max> <town clear> <town max>".
void arsenal() {
    for (const Radio &radio : kRadios) {
        const double standing = 1.4 + radio.antennaLength;
        const double clear = radio.sensitivityMin + kClearQuality * kSensitivitySpan;
        std::printf("arsenal %s %.0f %.0f %.0f %.0f\n", radio.className,
                    rangeTo(radio, clear, standing, Clutter::open, 0.0, NoiseEnvironment::rural),
                    rangeTo(radio, radio.sensitivityMin, standing, Clutter::open, 0.0, NoiseEnvironment::rural),
                    rangeTo(radio, clear, standing, Clutter::urban, 10.0, NoiseEnvironment::residential),
                    rangeTo(radio, radio.sensitivityMin, standing, Clutter::urban, 10.0, NoiseEnvironment::residential));
    }
}

} // namespace

int main(int argc, char **argv) {
    checks();
    shortWoodlandChecks();
    woodlandGeometryChecks();
    if (argc > 1 && std::strcmp(argv[1], "ranges") == 0) {
        ranges();
    }
    if (argc > 1 && std::strcmp(argv[1], "arsenal") == 0) {
        arsenal();
    }
    std::printf("\n%d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures;
}
