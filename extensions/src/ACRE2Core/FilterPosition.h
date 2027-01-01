#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "SoundMixdownEffect.h"

#include "AudioDsp.h"

#include <x3daudio.h>

// Most output channels handled (TeamSpeak speaker setups use far fewer)
#define MAX_OUTPUT_CHANNELS 32

class CFilterPosition
{
public:
    CFilterPosition(void);
    ~CFilterPosition(void);

    // post: per-voice state for TRE's spatial filtering; binaural: per-voice state for the 3D headphone audio (both may be null)
    acre::Result process(short* samples, int sampleCount, int channels, const unsigned int speakerMask, CSoundMixdownEffect *params,
        tre::dsp::SpatialPost *post, tre::dsp::Binaural *binaural = nullptr);

    X3DAUDIO_VECTOR getUpVector(X3DAUDIO_VECTOR inVector);

    unsigned int getChannelMask(const unsigned int channelMask);

private:
    X3DAUDIO_HANDLE p_X3DInstance;
    BOOL p_IsInitialized;
    unsigned int p_SpeakerMask = 0; // speaker layout p_X3DInstance was set up for
};
