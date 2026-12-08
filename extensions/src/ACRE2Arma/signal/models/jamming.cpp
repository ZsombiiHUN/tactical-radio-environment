#include "jamming.hpp"

#include <algorithm>
#include <cmath>

namespace tre {
namespace propagation {

bool jammerCovers(const double fMHz, const double bandMinMHz, const double bandMaxMHz) {
    const double low = (std::min)(bandMinMHz, bandMaxMHz);
    const double high = (std::max)(bandMinMHz, bandMaxMHz);
    const double halfChannel = kChannelBandwidthMHz / 2.0;
    return fMHz + halfChannel >= low && fMHz - halfChannel <= high;
}

double inChannelPowerMw(const double totalPowerMw, const double fMHz, const double bandMinMHz, const double bandMaxMHz) {
    if (!(totalPowerMw > 0.0) || !std::isfinite(totalPowerMw) || !jammerCovers(fMHz, bandMinMHz, bandMaxMHz)) {
        return 0.0;
    }
    const double width = std::fabs(bandMaxMHz - bandMinMHz);
    if (width <= kChannelBandwidthMHz) {
        return totalPowerMw;
    }
    return totalPowerMw * kChannelBandwidthMHz / width;
}

double noiseFloorRise(const double noiseFloorDbm, const double jammingDbm) {
    if (!(jammingDbm > kNoJammingDbm)) {
        return 0.0;
    }
    return 10.0 * std::log10(1.0 + std::pow(10.0, (jammingDbm - noiseFloorDbm) / 10.0));
}

double linkBudgetDbm(const double powerMw, const double txGainDbi, const double txInternalLossDb, const double rxGainDbi,
                     const double rxInternalLossDb, const double pathLossDb) {
    return 10.0 * std::log10(powerMw) + txGainDbi - txInternalLossDb + rxGainDbi - rxInternalLossDb - pathLossDb;
}

double cutoffFadeDbm(const double levelDbm, const double distanceM, const double cutoffM) {
    if (!(cutoffM > 0.0) || !(distanceM <= cutoffM) || !(levelDbm > kNoJammingDbm)) {
        return kNoJammingDbm;
    }
    const double fadeStart = cutoffM * (1.0 - kCutoffFadePart);
    if (distanceM <= fadeStart || levelDbm <= kCutoffFadeTargetDbm) {
        return levelDbm;
    }
    const double part = (distanceM - fadeStart) / (cutoffM - fadeStart);
    return levelDbm - part * (levelDbm - kCutoffFadeTargetDbm);
}

double jammingLevelDbm(const JammerLink &link, const Terrain *const terrain, LinkLoss *const breakdown) {
    const double channelMw = inChannelPowerMw(link.powerMw, link.fMHz, link.bandMinMHz, link.bandMaxMHz);
    if (!(channelMw > 0.0)) {
        return kNoJammingDbm;
    }
    const double dx = link.jammer.x - link.rx.x;
    const double dy = link.jammer.y - link.rx.y;
    const double dz = link.jammer.antennaAsl - link.rx.antennaAsl;
    const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!(distance <= link.cutoffM)) {
        return kNoJammingDbm;
    }

    const LinkLoss loss = linkLoss(link.jammer, link.rx, link.fMHz, terrain, link.terrainScale);
    if (breakdown) {
        *breakdown = loss;
    }
    const double level = linkBudgetDbm(channelMw, kJammerAntennaGainDbi, 0.0, link.rxGainDbi, link.rxInternalLossDb, loss.total());
    if (!std::isfinite(level)) {
        return kNoJammingDbm;
    }
    return cutoffFadeDbm(level, distance, link.cutoffM);
}

} // namespace propagation
} // namespace tre
