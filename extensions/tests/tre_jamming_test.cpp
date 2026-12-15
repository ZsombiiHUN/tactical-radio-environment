// Checks of TRE's jamming model (extensions/src/ACRE2Arma/signal/models/jamming.cpp) on top of the propagation model:
// the noise floor maths, barrage jammer bands, the jammer level process_jamming computes (jammingLevelDbm, the same
// function the extension calls once it has the receiving antenna's gain), the fade-out at the cut-off, and the range
// a radio keeps near a jammer (issue #15's k table) on flat ground, with a ridge in the way, and off the jammed band.
//
// Not covered here (SQF, checked by the engine harness tre-tests/run-jam-test.ps1): fnc_jammedSignal, the round and
// cache logic of fnc_getJammingAt, sides, the server's jammer registry and the Eden/Zeus modules.
//
// Usage: tre_jamming_test             run the checks (exit code = number of failures)
//        tre_jamming_test table       also print the k table for a range of jammer powers (for tuning)

#include "jamming.hpp"
#include "propagation_core.hpp"

#include <algorithm>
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
constexpr double kTowerHeight = 40.0;        // a radio tower's antenna: the game takes the tower's top from its
                                             // boundingBoxReal plus 1 m (fnc_jammerAntennaPosition), about 40 m for
                                             // Land_TTowerBig_2_F
constexpr double kTowerPowerW = 2000.0;      // JAMMER_DEFAULT_POWER: barrage tower jammer
constexpr double kBandMin = 30.0;            // JAMMER_DEFAULT_BAND: VHF low band
constexpr double kBandMax = 88.0;
constexpr double kUsableQuality = 0.27;      // the FM threshold of the radio sound (RadioVoice fmCarrierToNoise)
constexpr double kQualitySpanDb = 30.0;      // sensitivityMax - sensitivityMin
constexpr double kInternalLossDb = 3.0;      // per antenna (.aba files)
constexpr double kFrequency = 59.4;
constexpr double kNoCutoff = 1e9;            // the k table is physics: no gameplay cut-off
constexpr double kDefaultCutoff = 5000.0;    // tre_sys_jamming_cutoff default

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

// Wanted signal at the listener as process_signal computes it (propagation.cpp: linkBudgetDbm over linkLoss)
double wanted(const RadioClass &radio, const Terminal &talker, const Terminal &listener, const Terrain *terrain) {
    const LinkLoss loss = linkLoss(talker, listener, kFrequency, terrain, 1.0);
    return linkBudgetDbm(radio.powerMw, radio.gainDbi - kGroundImageGainDb, kInternalLossDb, radio.gainDbi - kGroundImageGainDb, kInternalLossDb,
                         withoutLocation(loss));
}

JammerLink jammerLink(const RadioClass &radio, const double powerW, const Terminal &jammer, const Terminal &listener, const double fMHz,
                      const double cutoff) {
    JammerLink link;
    link.jammer = jammer;
    link.rx = listener;
    link.fMHz = fMHz;
    link.powerMw = powerW * 1000.0;
    link.bandMinMHz = kBandMin;
    link.bandMaxMHz = kBandMax;
    link.rxGainDbi = radio.gainDbi - kGroundImageGainDb;
    link.rxInternalLossDb = kInternalLossDb;
    link.cutoffM = cutoff;
    link.terrainScale = 1.0;
    return link;
}

// Jammer level at the listener as process_jamming computes it (jammingLevelDbm), without the location variability
// (position noise the k table is not about)
double jamming(const RadioClass &radio, const double powerW, const Terminal &jammer, const Terminal &listener, const Terrain *terrain,
               const double fMHz = kFrequency, const double cutoff = kNoCutoff) {
    LinkLoss loss;
    const double level = jammingLevelDbm(jammerLink(radio, powerW, jammer, listener, fMHz, cutoff), terrain, &loss);
    return level > kNoJammingDbm ? level + loss.location : level;
}

// Signal quality the game ends up with: fnc_jammedSignal lowers the received level by the noise floor rise (this is
// its formula for a range factor of 1; the engine harness checks the SQF itself)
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

    // Link budget: 1 W (30 dBm), +2 dBi and +3 dBi antennas, 1 dB internal loss each, 100 dB path loss
    near(linkBudgetDbm(1000.0, 2.0, 1.0, 3.0, 1.0, 100.0), -67.0, 1e-9, "link budget: 30 + 2 - 1 + 3 - 1 - 100 = -67 dBm");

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
    near(inChannelPowerMw(INFINITY, 50.0, 30.0, 88.0), 0.0, 1e-12, "infinite power counts as off");
}

// process_jamming's level is the link budget of the in-channel power over the path loss: checked part by part on
// flat ground, so a sign or argument mix-up in jammingLevelDbm shows
void levelChecks() {
    const RadioClass &radio = kClasses[0];
    const Terminal jammer = at(0.0, 0.0, kTowerHeight);
    const Terminal listener = at(1500.0, 0.0, radio.antennaHeight);
    JammerLink link = jammerLink(radio, kTowerPowerW, jammer, listener, kFrequency, kDefaultCutoff);
    LinkLoss loss;
    const double level = jammingLevelDbm(link, nullptr, &loss);
    const double expected = 10.0 * std::log10(kTowerPowerW * 1000.0 * kChannelBandwidthMHz / (kBandMax - kBandMin)) + kJammerAntennaGainDbi
                            + link.rxGainDbi - link.rxInternalLossDb - loss.total();
    std::printf("  2 kW barrage tower 1.5 km away on flat ground: %.2f dBm (path loss %.1f dB)\n", level, loss.total());
    near(level, expected, 1e-9, "jammer level = in-channel power + jammer gain + rx gain - rx loss - path loss");
    check(loss.total() > 60.0 && loss.freeSpace > 60.0, "the path loss of the jammer link was computed", loss.total());

    JammerLink changed = link;
    changed.powerMw *= 2.0;
    near(jammingLevelDbm(changed, nullptr) - level, 3.0103, 1e-6, "twice the power: +3 dB");
    changed = link;
    changed.rxGainDbi += 4.0;
    near(jammingLevelDbm(changed, nullptr) - level, 4.0, 1e-6, "4 dB more receiving antenna gain: +4 dB");
    changed = link;
    changed.rxInternalLossDb += 2.0;
    near(jammingLevelDbm(changed, nullptr) - level, -2.0, 1e-6, "2 dB more receiver internal loss: -2 dB");
    changed = link;
    changed.bandMinMHz = kBandMax;
    changed.bandMaxMHz = kBandMin;
    near(jammingLevelDbm(changed, nullptr), level, 1e-9, "a band given high to low gives the same level");
    changed = link;
    changed.bandMinMHz = kBandMax - (kBandMax - kBandMin) / 2.0;
    near(jammingLevelDbm(changed, nullptr) - level, 3.0103, 1e-6, "half the band width: +3 dB in the channel");
    changed = link;
    changed.fMHz = 120.0;
    near(jammingLevelDbm(changed, nullptr), kNoJammingDbm, 1e-9, "off band: no jamming");
    changed = link;
    changed.powerMw = 0.0;
    near(jammingLevelDbm(changed, nullptr), kNoJammingDbm, 1e-9, "no power: no jamming");
}

// Cut-off: a strong spot jammer fades out to far below any noise floor before the cut-off, so crossing it is silent
void fadeChecks() {
    const RadioClass &radio = kClasses[0];
    const Terminal jammer = at(0.0, 0.0, kTowerHeight);
    const auto level = [&](const double x, const double cutoff = kDefaultCutoff) {
        JammerLink link = jammerLink(radio, 10000.0, jammer, at(x, 0.0, radio.antennaHeight), 59.4, cutoff);
        link.bandMinMHz = 59.39;
        link.bandMaxMHz = 59.41;
        return jammingLevelDbm(link, nullptr);
    };
    const double unfaded = level(4900.0, kNoCutoff);
    const double faded = level(4900.0);
    std::printf("  10 kW spot jammer 4.9 km away: %.1f dBm without a cut-off, %.1f dBm fading out\n", unfaded, faded);
    check(unfaded > radio.sensitivityMin + 20.0, "a 10 kW spot jammer is far above the noise floor at 4.9 km", unfaded - radio.sensitivityMin);
    check(faded < unfaded && faded > kNoJammingDbm, "4.9 km: fading out, not gone", faded);
    near(level(5100.0), kNoJammingDbm, 1e-9, "5.1 km: beyond the cut-off, no jamming");
    const double edge = level(4999.0);
    check(noiseFloorRise(radio.sensitivityMin, edge) < 0.01, "1 m before the cut-off the jammer raises the noise floor by under 0.01 dB",
          noiseFloorRise(radio.sensitivityMin, edge));
    near(level(3900.0), level(3900.0, kNoCutoff), 1e-9, "before the fade zone the cut-off changes nothing");

    // Falls through the fade zone (checked every 250 m: the location variability moves the level by a few dB
    // between nearby points), without a big step anywhere
    bool falling = true;
    for (double x = 4000.0; x < 4999.0; x += 250.0) {
        falling = falling && level((std::min)(x + 250.0, 4999.0)) < level(x);
    }
    check(falling, "the level falls through the fade zone", level(4999.0));
    double previous = level(3990.0);
    double worstStep = 0.0;
    for (double x = 4000.0; x <= 4999.0; x += 10.0) {
        const double now = level(x);
        worstStep = (std::max)(worstStep, std::fabs(previous - now));
        previous = now;
    }
    check(worstStep < 3.0, "no step over 3 dB per 10 m in the fade zone", worstStep);

    // The cut-off is the straight (3D) distance: a jammer 400 m above a receiver 4.99 km away horizontally is past it
    JammerLink high = jammerLink(radio, 10000.0, at(0.0, 0.0, 400.0), at(4990.0, 0.0, radio.antennaHeight), 59.4, kDefaultCutoff);
    near(jammingLevelDbm(high, nullptr), kNoJammingDbm, 1e-9, "the cut-off counts height too (3D distance)");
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
    // computing a jammer (sys_jamming, jammingLevelDbm's cutoffM), which is a gameplay limit, not physics.
    for (const RadioClass &radio : kClasses) {
        const double k1 = survivingRange(radio, kTowerPowerW, 1000.0) / 1000.0;
        const double k5 = survivingRange(radio, kTowerPowerW, 5000.0) / 5000.0;
        char what[120];
        std::snprintf(what, sizeof(what), "%s: k at 5 km within 30 %% of k at 1 km", radio.name);
        check(std::fabs(k5 / k1 - 1.0) <= 0.3, what, k5 / k1);
    }
}

void woodedJammerCheck() {
    auto tx = at(0.0, 50.0, 1.46);
    auto rx = at(60.0, 50.0, 1.46);
    tx.clutter = rx.clutter = Clutter::trees;
    tx.clutterHeight = rx.clutterHeight = 15.0;
    tx.coverDepth = rx.coverDepth = 150.0;
    rx.prc343 = true;
    const FunctionTerrain hill([](double x, double) { return 56.0 - std::fabs(x - 30.0) / 5.0; }, 5.0);
    auto link = jammerLink(kClasses[0], kTowerPowerW, tx, rx, 2400.0, kDefaultCutoff);
    link.bandMinMHz = 2390.0;
    link.bandMaxMHz = 2410.0;
    LinkLoss jam;
    const double level = jammingLevelDbm(link, &hill, &jam);
    link.rx.prc343 = false;
    check(level > kNoJammingDbm && std::fabs(level - jammingLevelDbm(link, &hill)) < 0.001,
          "wooded ridge: PRC-343 correction leaves jammer level unchanged", level);
    tx.prc343 = true;
    const auto voice = linkLoss(tx, rx, 2400.0, &hill, 1.0);
    check(jam.total() > voice.total() + 10.0, "wooded ridge: only the voice path receives overlap correction", jam.total() - voice.total());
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
    levelChecks();
    fadeChecks();
    tableChecks();
    terrainChecks();
    woodedJammerCheck();
    analogDigitalChecks();
    if (argc > 1 && std::strcmp(argv[1], "table") == 0) {
        printTable();
    }
    std::printf("\n%d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures;
}
