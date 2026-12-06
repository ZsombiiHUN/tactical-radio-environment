#pragma once

#include "compat.h"

#include "AcreSettings.h"
#include "AudioDsp.h"
#include "SoundMonoEffect.h"

#include <algorithm>

// Muffles a voice behind walls and objects: low-pass that follows the "occlusion" parameter
// (1 = clear line of sight, 0 = fully blocked), then the vehicle cabin sound that follows the "cabin"
// parameter (0 = no closed vehicle in between .. 1 = maximum). Off when TRE's enhanced audio is turned off.
class COcclusionEffect : public CSoundMonoEffect {
private:
    static constexpr int kBlockSize = 1024;
    tre::dsp::OcclusionFilter filter;
    tre::dsp::CabinFilter cabin;
public:
    COcclusionEffect() {
        this->setParam("occlusion", 1.0f);
        this->setParam("cabin", 0.0f);
    };

    void process(short *samples, int sampleCount) {
        if (CAcreSettings::getInstance()->getDisableEnhancedAudio()) {
            return;
        }
        const float occlusion = this->getParam("occlusion");
        const float cabinAmount = this->getParam("cabin");
        float buffer[kBlockSize];
        for (int start = 0; start < sampleCount; start += kBlockSize) {
            const int count = std::min(kBlockSize, sampleCount - start);
            for (int i = 0; i < count; ++i) {
                buffer[i] = static_cast<float>(samples[start + i]) * (1.0f / 32768.0f);
            }
            this->filter.process(buffer, count, occlusion);
            this->cabin.process(buffer, count, cabinAmount);
            for (int i = 0; i < count; ++i) {
                const float clamped = std::min(1.0f, std::max(-1.0f, buffer[i]));
                samples[start + i] = static_cast<short>(clamped * 32767.0f);
            }
        }
    };
};
