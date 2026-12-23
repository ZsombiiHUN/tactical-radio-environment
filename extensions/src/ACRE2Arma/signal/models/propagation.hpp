#pragma once

#include "models_common.hpp"
#include "propagation_core.hpp"
#include "jamming.hpp"
#include "../antenna/antenna.hpp"

namespace acre {
    namespace signal {
        namespace model {
            // TRE's radio propagation model (see propagation_core.hpp) on the loaded map's terrain, with the radios'
            // antenna patterns
            class propagation : public SignalModel {
            public:
                propagation() {}
                explicit propagation(map_p map_) { _map = map_; }

                // Received power of a link. Without a map the ground runs straight between the terminals' own
                // ground heights. A zero up vector means unknown (see antenna::gain). Omnidirectional ignores the antennas' patterns and uses a whip's horizon gain.
                void process(result *const result_, const tre::propagation::Terminal &tx_, const glm::vec3 &tx_dir_, const glm::vec3 &tx_up_,
                             const tre::propagation::Terminal &rx_, const glm::vec3 &rx_dir_, const glm::vec3 &rx_up_,
                             const antenna_p &tx_antenna_, const antenna_p &rx_antenna_, const float32_t frequency_MHz_,
                             const float32_t power_mW_, const float32_t terrain_scale_, const bool omnidirectional_,
                             tre::propagation::LinkLoss *const breakdown_ = nullptr);

                // Level of a jammer at a receiver (tre::propagation::jammingLevelDbm): from a jammer with an
                // omnidirectional antenna of kJammerAntennaGainDbi, power_mW_ spread over its band, faded out towards
                // the cut-off. The receiver's own antenna pattern counts, so a directional antenna pointed away from
                // the jammer helps.
                void process_jammer(result *const result_, const tre::propagation::Terminal &jammer_,
                                    const tre::propagation::Terminal &rx_, const glm::vec3 &rx_dir_, const glm::vec3 &rx_up_, const antenna_p &rx_antenna_,
                                    const float32_t frequency_MHz_, const float32_t power_mW_, const float32_t band_min_MHz_,
                                    const float32_t band_max_MHz_, const float32_t cutoff_m_, const float32_t terrain_scale_,
                                    const bool omnidirectional_, tre::propagation::LinkLoss *const breakdown_ = nullptr);

            private:
                // Path loss between two terminals on the loaded map (straight ground without a map), dB
                float32_t path_loss(const tre::propagation::Terminal &tx_, const tre::propagation::Terminal &rx_,
                                    const float32_t frequency_MHz_, const float32_t terrain_scale_,
                                    tre::propagation::LinkLoss *const breakdown_) const;
            };
        }
    }
}
