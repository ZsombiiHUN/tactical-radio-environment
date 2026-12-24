#include "FilterRadio.h"

#include "Log.h"

#include <algorithm>
#include <cmath>
#include <ctime>

#define BASE_DISTORTION_LEVEL 0.43f
#define RADIO_BLOCK_SIZE 4096

acre::Result CFilterRadio::process(short* samples, int sampleCount, int channels, acre::volume_t value, float noise, const bool isLoudSpeaker,
    const bool enhanced, const float signalModel, const short *voice) {
    const int total = sampleCount * channels;
    if (value <= 0.0f) {
        memset(samples, 0x00, total * sizeof(short));
        return acre::Result::ok;
    }

    const tre::dsp::RadioSetup setup = tre::dsp::unpackRadioSetup(signalModel);
    float buffer[RADIO_BLOCK_SIZE];
    float voiceBuffer[RADIO_BLOCK_SIZE];
    for (int start = 0; start < total; start += RADIO_BLOCK_SIZE) {
        const int count = std::min(RADIO_BLOCK_SIZE, total - start);
        for (int i = 0; i < count; ++i) {
            buffer[i] = static_cast<float>(samples[start + i]) * (1.0f / 32768.0f);
        }

        if (enhanced) {
            if (voice != nullptr) {
                for (int i = 0; i < count; ++i) {
                    voiceBuffer[i] = static_cast<float>(voice[start + i]) * (1.0f / 32768.0f);
                }
            }
            this->m_voice.process(buffer, count, value, setup, noise, isLoudSpeaker, voice != nullptr ? voiceBuffer : nullptr);
        } else {
            this->processLegacy(buffer, count, value, noise, isLoudSpeaker);
        }

        for (int i = 0; i < count; ++i) {
            const float clamped = std::min(1.0f, std::max(-1.0f, buffer[i]));
            samples[start + i] = tre::dsp::toShort(clamped * 32767.0f);
        }
    }
    return acre::Result::ok;
}

// The ACRE2 radio sound, kept for players who turn TRE's enhanced audio off.
void CFilterRadio::processLegacy(float *buffer, int count, acre::volume_t value, float noise, const bool isLoudSpeaker) {
    float *floatPointer[1] = { buffer };

    // Boost it
    for (int i = 0; i < count; i++) {
        buffer[i] = buffer[i] * 3.0f;
    }

    if (noise) {
        this->mixPinkNoise(buffer, count, 1.25f - (1.25f - value) * noise);
        this->mixWhiteNoise(buffer, count, 1.25f - (1.25f - value) * noise);
    }

    // Mix noise
    this->m_RingModulate.mix(buffer, count, value);

    // Fold back
    Dsp::foldback(buffer, count, value);

    // shelf it
    this->m_LowPass.process(count, floatPointer);
    this->m_HighPass.process(count, floatPointer);

    // Drop low-end if on speakerphone
    if (isLoudSpeaker) {
        this->m_lowShelf.process(count, floatPointer);
    }
}

acre::Result CFilterRadio::mixPinkNoise(float *buffer, int numSamples, acre::volume_t value) {

    float inverse_value = 1.25f - value;
    for (int i = 0; i < numSamples; i++) {
        float noise = this->m_PinkNoise.tick() * (0.35f * inverse_value);
        buffer[i] = (buffer[i] + noise) - (noise * buffer[i]);
    }

    return acre::Result::ok;
}

acre::Result CFilterRadio::mixWhiteNoise(float *buffer, int numSamples, acre::volume_t value) {

    float inverse_value = 1.25f - value;
    for (int i = 0; i < numSamples; i++) {
        float noise = Dsp::whitenoise() * (0.001f *inverse_value);
        buffer[i] = buffer[i] + noise;
    }

    return acre::Result::ok;
}

CFilterRadio::CFilterRadio(void)
{
    srand((unsigned int)time(0));
    this->m_HighPass.setup (TS_SAMPLE_RATE, 750, 0.97);
    this->m_LowPass.setup (TS_SAMPLE_RATE, 4000, 2.0);
    this->m_lowShelf.setup(TS_SAMPLE_RATE, 1000, -10, 1);
    this->m_PinkNoise.clear();
}

CFilterRadio::~CFilterRadio(void)
{
}
