#pragma once

#include "compat.h"

#include "Macros.h"
#include "Types.h"
#include "Lockable.h"
#include "SoundMonoEffect.h"
#include "SoundMixdownEffect.h"
#include <string>
#include <algorithm>
#include <array>
#include <vector>

class CSoundChannelMono : public CLockable {
protected:
    int bufferMaxSize;
    short *buffer;
    std::vector<short> voiceBuffer; // voice of the samples in buffer, empty until In is given one
    int bufferLength;
    int bufferPos;
    bool oneShot;
    std::array<CSoundMonoEffect *, 8> effects;
    std::array<CSoundMixdownEffect *, 8> mixdownEffects;
    void init( int length, bool singleShot );
public:
    CSoundChannelMono();
    CSoundChannelMono( int length );
    CSoundChannelMono( int length, bool singleShot );

    ~CSoundChannelMono();
    // voice (optional, mono): the part of the samples that is the talker's voice, without their game sound (radio
    // background): the radio's AGC follows it. Without it the samples are all voice.
    int In(const short *samples, int sampleCount, const int channels, const short *voice = nullptr);
    // voice (optional): gets the voice of the same samples
    int Out(short *samples, int sampleCount, short *voice = nullptr);
    int GetCurrentBufferSize() { return this->bufferLength-this->bufferPos; };
    bool IsOneShot() { return this->oneShot; };
    CSoundMonoEffect * setEffectInsert(int index, std::string type);
    CSoundMonoEffect * getEffectInsert(int index);
    CSoundMixdownEffect * setMixdownEffectInsert(int index, std::string type);
    CSoundMixdownEffect * getMixdownEffectInsert(int index);
    void clearEffectInsert(int index);
};
