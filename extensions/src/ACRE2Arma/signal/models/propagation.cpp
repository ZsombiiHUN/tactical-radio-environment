#include "propagation.hpp"

#include <algorithm>
#include <cmath>

namespace {
    // Horizon gain of a vertical whip without the ground's image (see kGroundImageGainDb), for omnidirectional radios
    constexpr float32_t kOmnidirectionalGainDbi = 2.0f;

    class MapTerrain : public tre::propagation::Terrain {
    public:
        explicit MapTerrain(acre::signal::map *map_) : _map(map_) {}
        double elevation(const double x_, const double y_) const override {
            return static_cast<double>(_map->elevation(static_cast<float32_t>(x_), static_cast<float32_t>(y_)));
        }
        double spacing() const override { return static_cast<double>(_map->cell_size()); }
    private:
        acre::signal::map *_map;
    };
}

void acre::signal::model::propagation::process(result *const result_, const tre::propagation::Terminal &tx_, const glm::vec3 &tx_dir_, const glm::vec3 &tx_up_,
                                                const tre::propagation::Terminal &rx_, const glm::vec3 &rx_dir_, const glm::vec3 &rx_up_,
                                                const antenna_p &tx_antenna_, const antenna_p &rx_antenna_, const float32_t frequency_MHz_,
                                                const float32_t power_mW_, const float32_t terrain_scale_, const bool omnidirectional_,
                                                tre::propagation::LinkLoss *const breakdown_) {
    const glm::vec3 tx_pos(static_cast<float32_t>(tx_.x), static_cast<float32_t>(tx_.y), static_cast<float32_t>(tx_.antennaAsl));
    const glm::vec3 rx_pos(static_cast<float32_t>(rx_.x), static_cast<float32_t>(rx_.y), static_cast<float32_t>(rx_.antennaAsl));

    float32_t tx_gain = kOmnidirectionalGainDbi;
    float32_t rx_gain = kOmnidirectionalGainDbi;
    if (!omnidirectional_) {
        tx_gain = tx_antenna_->gain(tx_dir_, tx_up_, rx_pos - tx_pos, frequency_MHz_) - static_cast<float32_t>(tre::propagation::kGroundImageGainDb);
        rx_gain = rx_antenna_->gain(rx_dir_, rx_up_, tx_pos - rx_pos, frequency_MHz_) - static_cast<float32_t>(tre::propagation::kGroundImageGainDb);
    }

    const float32_t budget = static_cast<float32_t>(tre::propagation::linkBudgetDbm(
        static_cast<double>(power_mW_), static_cast<double>(tx_gain), static_cast<double>(tx_antenna_->getInternalLoss_dBm()),
        static_cast<double>(rx_gain), static_cast<double>(rx_antenna_->getInternalLoss_dBm()),
        static_cast<double>(path_loss(tx_, rx_, frequency_MHz_, terrain_scale_, breakdown_))));
    result_->result_dbm = budget;
    result_->result_v = dbm_to_v(budget, 50.0f);
}

void acre::signal::model::propagation::process_jammer(result *const result_, const tre::propagation::Terminal &jammer_,
                                                       const tre::propagation::Terminal &rx_, const glm::vec3 &rx_dir_, const glm::vec3 &rx_up_, const antenna_p &rx_antenna_,
                                                       const float32_t frequency_MHz_, const float32_t power_mW_, const float32_t band_min_MHz_,
                                                       const float32_t band_max_MHz_, const float32_t cutoff_m_, const float32_t terrain_scale_,
                                                       const bool omnidirectional_, tre::propagation::LinkLoss *const breakdown_) {
    const glm::vec3 jammer_pos(static_cast<float32_t>(jammer_.x), static_cast<float32_t>(jammer_.y), static_cast<float32_t>(jammer_.antennaAsl));
    const glm::vec3 rx_pos(static_cast<float32_t>(rx_.x), static_cast<float32_t>(rx_.y), static_cast<float32_t>(rx_.antennaAsl));

    float32_t rx_gain = kOmnidirectionalGainDbi;
    if (!omnidirectional_) {
        rx_gain = rx_antenna_->gain(rx_dir_, rx_up_, jammer_pos - rx_pos, frequency_MHz_) - static_cast<float32_t>(tre::propagation::kGroundImageGainDb);
    }

    tre::propagation::JammerLink link;
    link.jammer = jammer_;
    link.rx = rx_;
    link.fMHz = static_cast<double>(frequency_MHz_);
    link.powerMw = static_cast<double>(power_mW_);
    link.bandMinMHz = static_cast<double>(band_min_MHz_);
    link.bandMaxMHz = static_cast<double>(band_max_MHz_);
    link.rxGainDbi = static_cast<double>(rx_gain);
    link.rxInternalLossDb = static_cast<double>(rx_antenna_->getInternalLoss_dBm());
    link.cutoffM = static_cast<double>(cutoff_m_);
    link.terrainScale = static_cast<double>(terrain_scale_);

    MapTerrain terrain(_map.get());
    const float32_t level = static_cast<float32_t>(tre::propagation::jammingLevelDbm(link, _map ? &terrain : nullptr, breakdown_));
    result_->result_dbm = level;
    result_->result_v = level > static_cast<float32_t>(tre::propagation::kNoJammingDbm) ? dbm_to_v(level, 50.0f) : 0.0f;
}

float32_t acre::signal::model::propagation::path_loss(const tre::propagation::Terminal &tx_, const tre::propagation::Terminal &rx_,
                                                      const float32_t frequency_MHz_, const float32_t terrain_scale_,
                                                      tre::propagation::LinkLoss *const breakdown_) const {
    MapTerrain terrain(_map.get());
    const tre::propagation::LinkLoss loss = tre::propagation::linkLoss(tx_, rx_, static_cast<double>(frequency_MHz_),
                                                                       _map ? &terrain : nullptr, static_cast<double>(terrain_scale_));
    if (breakdown_) {
        *breakdown_ = loss;
    }
    return static_cast<float32_t>(loss.total());
}
