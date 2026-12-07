#include "jamming.hpp"

#include <algorithm>
#include <cmath>

namespace tre {
namespace propagation {

namespace {
constexpr double kNothingDbm = -1000.0;
}

bool jammerCovers(const double fMHz, const double bandMinMHz, const double bandMaxMHz) {
    const double low = (std::min)(bandMinMHz, bandMaxMHz);
    const double high = (std::max)(bandMinMHz, bandMaxMHz);
    const double halfChannel = kChannelBandwidthMHz / 2.0;
    return fMHz + halfChannel >= low && fMHz - halfChannel <= high;
}

double inChannelPowerMw(const double totalPowerMw, const double fMHz, const double bandMinMHz, const double bandMaxMHz) {
    if (!(totalPowerMw > 0.0) || !jammerCovers(fMHz, bandMinMHz, bandMaxMHz)) {
        return 0.0;
    }
    const double width = std::fabs(bandMaxMHz - bandMinMHz);
    if (width <= kChannelBandwidthMHz) {
        return totalPowerMw;
    }
    return totalPowerMw * kChannelBandwidthMHz / width;
}

double noiseFloorRise(const double noiseFloorDbm, const double jammingDbm) {
    if (!(jammingDbm > kNothingDbm)) {
        return 0.0;
    }
    return 10.0 * std::log10(1.0 + std::pow(10.0, (jammingDbm - noiseFloorDbm) / 10.0));
}

double powerSumDbm(const double *const levelsDbm, const int count) {
    double sumMw = 0.0;
    for (int i = 0; i < count; ++i) {
        if (levelsDbm[i] > kNothingDbm) {
            sumMw += std::pow(10.0, levelsDbm[i] / 10.0);
        }
    }
    return sumMw > 0.0 ? 10.0 * std::log10(sumMw) : kNothingDbm;
}

} // namespace propagation
} // namespace tre
