#pragma once

#include "models_common.hpp"
#include "propagation_core.hpp"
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
                // ground heights. Omnidirectional ignores the antennas' patterns and uses a whip's horizon gain.
                void process(result *const result_, const tre::propagation::Terminal &tx_, const glm::vec3 &tx_dir_,
                             const tre::propagation::Terminal &rx_, const glm::vec3 &rx_dir_,
                             const antenna_p &tx_antenna_, const antenna_p &rx_antenna_, const float32_t frequency_MHz_,
                             const float32_t power_mW_, const float32_t terrain_scale_, const bool omnidirectional_,
                             tre::propagation::LinkLoss *const breakdown_ = nullptr);
            };
        }
    }
}
