#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"

#include "AcreDsp.h"
#include "RadioVoice.h"

#define TS_SAMPLE_RATE 48000

class CFilterRadio
{
public:
    CFilterRadio(void);
    ~CFilterRadio(void);

    // samples: mono audio. value: signal quality 0..1. noise: hiss and clicks allowed.
    // enhanced: TRE radio voice; false keeps the ACRE2 sound.
    // voice: the talker's voice alone, for the AGC, when samples also holds their game sound (RadioVoice::process); mono.
    // signalModel: the radios of the link, tre::dsp::packRadioSetup (0 generic analog, 1 generic digital); only used when enhanced.
    acre::Result process(short* samples, int sampleCount, int channels, acre::volume_t value, float noise, const bool isLoudSpeaker,
        const bool enhanced, const float signalModel, const short *voice = nullptr);

    Dsp::SimpleFilter<Dsp::RBJ::HighPass, 1> m_HighPass;
    Dsp::SimpleFilter<Dsp::RBJ::LowPass, 1> m_LowPass;
    Dsp::SimpleFilter<Dsp::RBJ::LowShelf, 1> m_lowShelf;
    Dsp::PinkNoise m_PinkNoise;
    Dsp::RingModulate m_RingModulate;
    tre::dsp::RadioVoice m_voice;
protected:
    void processLegacy(float *buffer, int count, acre::volume_t value, float noise, const bool isLoudSpeaker);
    acre::Result mixWhiteNoise(float *buffer, int numSamples, acre::volume_t signal);
    acre::Result mixPinkNoise(float *buffer, int numSamples, acre::volume_t signal);
};
