#include "RadioNoise.h"

#include <algorithm>

namespace tre {
namespace dsp {

void ReceiverNoise::process(float *const samples, const int count, const float quality, const RadioSetup &setup, const bool loudSpeaker) {
    std::fill(samples, samples + count, 0.0f);
    RadioSetup analog = setup;
    analog.profile = RadioProfile::analog;
    m_voice.process(samples, count, std::min(1.0f, std::max(0.0f, quality)), analog, true, loudSpeaker);
    for (int i = 0; i < count; ++i) {
        samples[i] *= kIdleLevel;
    }
}

void ReceiverNoise::reset() {
    m_voice.reset();
}

} // namespace dsp
} // namespace tre
