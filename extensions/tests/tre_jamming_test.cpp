// Checks of TRE's jamming model (extensions/src/ACRE2Arma/signal/models/jamming.cpp) on top of the propagation model:
// the noise floor maths, barrage jammer bands, and the range a radio keeps near a jammer (issue #15's k table) on flat
// ground, with a ridge in the way, and off the jammed band.
//
// Usage: tre_jamming_test             run the checks (exit code = number of failures)
//        tre_jamming_test table       also print the k table for a range of jammer powers (for tuning)

#include "jamming.hpp"
#include "propagation_core.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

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

class FunctionTerrain : public Terrain {
public:
    explicit FunctionTerrain(std::function<double(double, double)> f, double spacing = 7.5) : m_f(std::move(f)), m_spacing(spacing) {}
    double elevation(double x, double y) const override { return m_f(x, y); }
    double spacing() const override { return m_spacing; }
private:
    std::function<double(double, double)> m_f;
    double m_spacing;
};

// These mirror the game (addons/sys_jamming): keep them in step
constexpr double kTowerHeight = 40.0;        // JAMMER_TOWER_HEIGHT: antenna on top of a radio tower
constexpr double kTowerPowerW = 2000.0;      // JAMMER_DEFAULT_POWER: barrage tower jammer
constexpr double kBandMin = 30.0;            // JAMMER_DEFAULT_BAND: VHF low band
constexpr double kBandMax = 88.0;
constexpr double kUsableQuality = 0.27;      // the FM threshold of the radio sound (RadioVoice fmCarrierToNoise)
constexpr double kQualitySpanDb = 30.0;      // sensitivityMax - sensitivityMin
constexpr double kInternalLossDb = 3.0;      // per antenna (.aba files)
constexpr double kFrequency = 59.4;

struct RadioClass {
    const char *name;
    double powerMw;
    double gainDbi;          // horizon gain from the .aba file
    double antennaHeight;    // m above the ground
    double sensitivityMin;
    double k[3];             // issue #15 targets at 200 m, 1 km, 3 km from the jammer
};

const RadioClass kClasses[] = {
    {"handheld PRC-152 (5 W)",       5000.0, 4.9, 2.4, -118.0, {0.2, 0.2, 0.2}},
    {"manpack PRC-117F (20 W)",     20000.0, 5.0, 2.6, -118.0, {0.35, 0.35, 0.35}},
    {"vehicle VRC-110 (20 W, mast)", 20000.0, 5.0, 5.2, -118.0, {0.6, 0.6, 0.6}},
};
const double kJammerDistances[] = {200.0, 1000.0, 3000.0};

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

// Wanted signal at the listener as the game computes it (sys_signal + process_signal)
double wanted(const RadioClass &radio, const Terminal &talker, const Terminal &listener, const Terrain *terrain) {
    const LinkLoss loss = linkLoss(talker, listener, kFrequency, terrain, 1.0);
    return 10.0 * std::log10(radio.powerMw) + 2.0 * (radio.gainDbi - kGroundImageGainDb) - 2.0 * kInternalLossDb - withoutLocation(loss);
}

// Jammer level at the listener (process_jamming)
double jamming(const RadioClass &radio, const double powerW, const Terminal &jammer, const Terminal &listener, const Terrain *terrain,
               const double fMHz = kFrequency) {
    const double channelMw = inChannelPowerMw(powerW * 1000.0, fMHz, kBandMin, kBandMax);
    if (channelMw <= 0.0) {
        return -1000.0;
    }
    const LinkLoss loss = linkLoss(jammer, listener, fMHz, terrain, 1.0);
    return 10.0 * std::log10(channelMw) + kJammerAntennaGainDbi + (radio.gainDbi - kGroundImageGainDb) - kInternalLossDb - withoutLocation(loss);
}

// Signal quality the game ends up with (fnc_getSignal: received level lowered by the noise floor rise)
double quality(const RadioClass &radio, const double signalDbm, const double jamDbm) {
    const double jammed = signalDbm - noiseFloorRise(radio.sensitivityMin, jamDbm);
    return (std::min)(1.0, (std::max)(0.0, (jammed - radio.sensitivityMin) / kQualitySpanDb));
}

// Largest talker distance that still gives a usable link to a listener jammerDistance from the jammer. The talker
// stands on the far side of the listener (further from the jammer).
double survivingRange(const RadioClass &radio, const double powerW, const double jammerDistance, const Terrain *terrain = nullptr) {
    const auto ground = [terrain](const double x) { return terrain ? terrain->elevation(x, 0.0) : 0.0; };
    const Terminal jammer = at(0.0, ground(0.0), kTowerHeight);
    const Terminal listener = at(jammerDistance, ground(jammerDistance), radio.antennaHeight);
    const double jam = jamming(radio, powerW, jammer, listener, terrain);
    double last = 0.0;
    for (double d = 5.0; d <= 20000.0; d *= 1.02) {
        const double x = jammerDistance + d;
        const Terminal talker = at(x, ground(x), radio.antennaHeight);
        if (quality(radio, wanted(radio, talker, listener, terrain), jam) >= kUsableQuality) {
            last = d;
        } else {
            break;
        }
    }
    return last;
}

// The same without any jammer
double unjammedRange(const RadioClass &radio, const double listenerX, const Terrain *terrain = nullptr) {
    const auto ground = [terrain](const double x) { return terrain ? terrain->elevation(x, 0.0) : 0.0; };
    const Terminal listener = at(listenerX, ground(listenerX), radio.antennaHeight);
    double last = 0.0;
    for (double d = 5.0; d <= 60000.0; d *= 1.02) {
        const double x = listenerX + d;
        const Terminal talker = at(x, ground(x), radio.antennaHeight);
        if (quality(radio, wanted(radio, talker, listener, terrain), -1000.0) >= kUsableQuality) {
            last = d;
        } else {
            break;
        }
    }
    return last;
}

void mathChecks() {
    // Noise floor rise: equal jamming and noise doubles the noise (+3.01 dB); far below it does nothing; far above
    // it the floor follows the jamming
    near(noiseFloorRise(-118.0, -118.0), 3.0103, 1e-3, "jamming equal to the noise floor raises it by 3 dB");
    near(noiseFloorRise(-118.0, -148.0), 0.0043, 1e-3, "jamming 30 dB below the noise floor: no rise");
    near(noiseFloorRise(-118.0, -78.0), 40.0, 1e-3, "jamming 40 dB above the noise floor: rise 40 dB");
    near(noiseFloorRise(-118.0, -1000.0), 0.0, 1e-12, "no jammer: no rise");

    // Power sum: two equal jammers are 3 dB more than one; nothing plus something is that something
    {
        const double two[] = {-90.0, -90.0};
        near(powerSumDbm(two, 2), -86.9897, 1e-3, "two equal jammers add 3 dB");
        const double one[] = {-1000.0, -75.0};
        near(powerSumDbm(one, 2), -75.0, 1e-9, "a missing jammer adds nothing");
        near(powerSumDbm(one, 1), -1000.0, 1e-9, "no jammers sum to nothing");
    }

    // Bands: a 30-88 MHz barrage covers 30 and 88, not 88.5 or 120; a 400-470 MHz jammer does not touch VHF
    check(jammerCovers(30.0, 30.0, 88.0) && jammerCovers(88.0, 30.0, 88.0), "band edges are covered", 0.0);
    check(!jammerCovers(88.5, 30.0, 88.0), "88.5 MHz is outside a 30-88 MHz jammer", 88.5);
    check(!jammerCovers(59.4, 400.0, 470.0), "a UHF jammer leaves VHF alone", 59.4);
    check(jammerCovers(59.4, 88.0, 30.0), "a band given high to low still works", 59.4);

    // Barrage: the channel's share of the band; spot (narrower than a channel): all of it
    near(inChannelPowerMw(58000.0, 50.0, 30.0, 88.0), 25.0, 1e-9, "58 W over 58 MHz: 25 mW per 25 kHz channel");
    near(inChannelPowerMw(1000.0, 50.0, 49.99, 50.01), 1000.0, 1e-9, "a spot jammer puts all its power in the channel");
    near(inChannelPowerMw(1000.0, 120.0, 30.0, 88.0), 0.0, 1e-12, "off band: no power");
    near(inChannelPowerMw(-5.0, 50.0, 30.0, 88.0), 0.0, 1e-12, "negative power counts as off");
}

void tableChecks() {
    // Issue #15: a link survives while the talker is closer than k x the listener's distance to the jammer. Checked
    // on flat open ground with the default tower jammer, within 25 %.
    for (const RadioClass &radio : kClasses) {
        for (int i = 0; i < 3; ++i) {
            const double distance = kJammerDistances[i];
            const double range = survivingRange(radio, kTowerPowerW, distance);
            const double k = range / distance;
            char what[160];
            std::snprintf(what, sizeof(what), "%s, %.0f m from the jammer: k = %.2f (target %.2f +-25 %%)", radio.name, distance, k, radio.k[i]);
            check(k >= radio.k[i] * 0.75 && k <= radio.k[i] * 1.25, what, k);
        }
    }

    // Bigger radios hold out better, and a jammer never makes a link longer than without it
    for (const double distance : kJammerDistances) {
        const double handheld = survivingRange(kClasses[0], kTowerPowerW, distance);
        const double manpack = survivingRange(kClasses[1], kTowerPowerW, distance);
        const double vehicle = survivingRange(kClasses[2], kTowerPowerW, distance);
        check(handheld < manpack && manpack < vehicle, "handheld < manpack < vehicle near a jammer", manpack - handheld);
        check(vehicle <= unjammedRange(kClasses[2], distance), "jammed range never exceeds the unjammed range", vehicle);
    }

    // The rule of thumb: k barely changes with the distance to the jammer (ground waves fall off with the 4th power of
    // distance for both signals), so at 5 km it is still about the 1 km value. Past the cut-off the game stops
    // computing a jammer (sys_jamming), which is a gameplay limit, not physics.
    for (const RadioClass &radio : kClasses) {
        const double k1 = survivingRange(radio, kTowerPowerW, 1000.0) / 1000.0;
        const double k5 = survivingRange(radio, kTowerPowerW, 5000.0) / 5000.0;
        char what[120];
        std::snprintf(what, sizeof(what), "%s: k at 5 km within 30 %% of k at 1 km", radio.name);
        check(std::fabs(k5 / k1 - 1.0) <= 0.3, what, k5 / k1);
    }
}

void terrainChecks() {
    // A 60 m ridge halfway between the jammer and a listener 2 km away shields the listener: the jammer level drops
    // by more than 10 dB and the range grows a lot. The ridge is short in x so it does not block the talker.
    const FunctionTerrain ridge([](double x, double) { return std::fabs(x - 1000.0) < 30.0 ? 60.0 : 0.0; }, 5.0);
    const RadioClass &radio = kClasses[0];
    const Terminal jammer = at(0.0, 0.0, kTowerHeight);
    const Terminal listener = at(2000.0, 0.0, radio.antennaHeight);
    const double open = jamming(radio, kTowerPowerW, jammer, listener, nullptr);
    const double masked = jamming(radio, kTowerPowerW, jammer, listener, &ridge);
    std::printf("  jammer at the listener: %.1f dBm in the open, %.1f dBm behind the ridge\n", open, masked);
    check(open - masked > 10.0, "a ridge between jammer and listener takes more than 10 dB off the jamming", open - masked);
    const double openRange = survivingRange(radio, kTowerPowerW, 2000.0);
    const double maskedRange = survivingRange(radio, kTowerPowerW, 2000.0, &ridge);
    std::printf("  handheld 2 km from the jammer: %.0f m in the open, %.0f m behind the ridge\n", openRange, maskedRange);
    check(maskedRange > 1.6 * openRange, "behind the ridge the range is clearly restored", maskedRange / openRange);

    // Off the jammed band: a PRC-152 on 120 MHz right next to a 30-88 MHz jammer is not affected at all
    const Terminal close = at(200.0, 0.0, radio.antennaHeight);
    near(jamming(radio, kTowerPowerW, jammer, close, nullptr, 120.0), -1000.0, 1e-9, "120 MHz next to a VHF-low jammer: no jamming");
}

void analogDigitalChecks() {
    // Next to the jammer the noise floor rises far above the squelch (default -116 + 3 dBm): an analog radio's
    // squelch opens on the jamming alone, so it hisses with nobody transmitting
    const RadioClass &radio = kClasses[0];
    const Terminal jammer = at(0.0, 0.0, kTowerHeight);
    for (const double distance : {200.0, 1000.0, 3000.0}) {
        const Terminal listener = at(distance, 0.0, radio.antennaHeight);
        const double floor = radio.sensitivityMin + noiseFloorRise(radio.sensitivityMin, jamming(radio, kTowerPowerW, jammer, listener, nullptr));
        char what[120];
        std::snprintf(what, sizeof(what), "%.0f m from the jammer the noise floor (%.1f dBm) opens the default squelch", distance, floor);
        check(floor > -116.0 + 3.0, what, floor);
    }
}

void printTable() {
    std::printf("\nk (talker distance / listener's distance to the jammer) for a usable link (q >= %.2f), flat open ground,\n", kUsableQuality);
    std::printf("tower jammer %.0f m high, 30-88 MHz barrage, at %.1f MHz\n", kTowerHeight, kFrequency);
    for (const double power : {500.0, 1000.0, 2000.0, 4000.0, 8000.0}) {
        std::printf("\n%.0f W\n%-32s", power, "radio");
        for (const double distance : {100.0, 200.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0}) {
            std::printf(" %7.0fm", distance);
        }
        std::printf("\n");
        for (const RadioClass &radio : kClasses) {
            std::printf("%-32s", radio.name);
            for (const double distance : {100.0, 200.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0}) {
                std::printf(" %8.2f", survivingRange(radio, power, distance) / distance);
            }
            std::printf("\n");
        }
    }
}

} // namespace

int main(int argc, char **argv) {
    mathChecks();
    tableChecks();
    terrainChecks();
    analogDigitalChecks();
    if (argc > 1 && std::strcmp(argv[1], "table") == 0) {
        printTable();
    }
    std::printf("\n%d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures;
}
