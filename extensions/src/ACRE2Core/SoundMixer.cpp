#include "compat.h"

#include "Log.h"

#include "SoundMixer.h"

#include "AcreSettings.h"
#include "Engine.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <vector>

thread_local tre::dsp::Room *CSoundMixer::activeRoomPtr = nullptr;

bool CSoundMixer::acquireChannel(CSoundChannelMono **returnChannel) { 
    return this->acquireChannel(returnChannel, 4800); 
}

bool CSoundMixer::acquireChannel(CSoundChannelMono **returnChannel, int bufferSize) { 
    return this->acquireChannel(returnChannel, bufferSize, true); 
}

bool CSoundMixer::acquireChannel(CSoundChannelMono **returnChannel, int bufferSize, bool singleShot) {
    this->lock();
    *returnChannel = new CSoundChannelMono(bufferSize, singleShot); 
    this->channelList.insert(*returnChannel); 
    this->unlock();
    return true; 
}


void CSoundMixer::mixDown(short* samples, int sampleCount, int channels, const unsigned int speakerMask) {
    // Reused buffers: no allocation per audio callback
    thread_local std::vector<short> monoBuffer;
    thread_local std::vector<short> mixBuffer;
    if (sampleCount <= 0 || channels <= 0) {
        return;
    }
    monoBuffer.resize(static_cast<size_t>(sampleCount));
    mixBuffer.resize(static_cast<size_t>(sampleCount) * static_cast<size_t>(channels));
    short *monoSamples = monoBuffer.data();
    short *mixSamples = mixBuffer.data();
    CSoundChannelMono *channel;
    CSoundMonoEffect *monoEffect;
    CSoundMixdownEffect *mixdownEffect;
    std::set<CSoundChannelMono *> cleanUp;
    this->lock();

    // 3D headphone audio: voices in the world send to the shared room sound while they are mixed.
    const bool roomOn = channels == 2 && !CAcreSettings::getInstance()->getDisableHrtf()
        && !CAcreSettings::getInstance()->getDisablePosition();
    if (roomOn) {
        CPlayer *const self = CEngine::getInstance()->getSelf();
        if (self) {
            this->room.setEnvironment(self->getEnclosure(), self->getRoomSize());
        }
        // TeamSpeak stops calling the mixer while the game is disconnected: drop the old echo after such a gap.
        const auto now = std::chrono::steady_clock::now();
        if (this->roomWasOn && now - this->lastMix > std::chrono::milliseconds(250)) {
            this->room.reset();
        }
        this->lastMix = now;
        this->room.begin(sampleCount);
        activeRoomPtr = &this->room;
    } else {
        activeRoomPtr = nullptr;
    }
    for (auto it = channelList.begin(); it != channelList.end(); ++it) {
        memset(monoSamples, 0x00, sampleCount*sizeof(short) );
        memset(mixSamples, 0x00, sampleCount*channels*sizeof(short) );
        channel = (CSoundChannelMono *)*it;
        channel->lock();
        if (channel->GetCurrentBufferSize() > 0) {
            
            channel->Out(monoSamples, sampleCount);
            for (int i = 0; i < 8; ++i) {
                monoEffect = channel->getEffectInsert(i);
                if (monoEffect) {
                    monoEffect->lock();
                    monoEffect->process(monoSamples, sampleCount);
                    monoEffect->unlock();
                }
            }
        
            int sourceSamplePos = 0;
            for (int x = 0; x < sampleCount * channels; x+=channels) {
                for (int i = 0; i < channels; i++) {
                    mixSamples[x+i] = monoSamples[sourceSamplePos];
                            
                }
                sourceSamplePos++;
            }
            
            for (int i = 0; i < 8; ++i) {
                mixdownEffect = channel->getMixdownEffectInsert(i);
                if (mixdownEffect) {
                    mixdownEffect->lock();
                    mixdownEffect->process(mixSamples, sampleCount, channels, speakerMask);
                    mixdownEffect->unlock();
                }
            }
            
            for (int i = 0; i < sampleCount*channels; ++i) {
                //mixSamples[i] = mixSamples[i]*1.75f;
                if (samples[i]+mixSamples[i] >= SHRT_MAX) {
                    samples[i] = SHRT_MAX;
                    //LOG("CLIPPING!");
                } else if (samples[i]+mixSamples[i] <= SHRT_MIN) {
                    samples[i] = SHRT_MIN;
                    //LOG("CLIPPING!");
                } else {
                    samples[i] += mixSamples[i];
                }                        
            }
        } else {
            if (channel->IsOneShot()) {
                cleanUp.insert(channel);
            }
        }
        channel->unlock();
    }
    if (cleanUp.size() > 0) {
        for (auto it = cleanUp.begin(); it != cleanUp.end(); ++it) {
            this->releaseChannel((CSoundChannelMono *)*it);
        }
    }
    activeRoomPtr = nullptr;

    if (roomOn) {
        thread_local std::vector<float> roomLeft;
        thread_local std::vector<float> roomRight;
        roomLeft.resize(static_cast<size_t>(sampleCount));
        roomRight.resize(static_cast<size_t>(sampleCount));
        if (this->room.process(roomLeft.data(), roomRight.data(), sampleCount)) {
            for (int f = 0; f < sampleCount; ++f) {
                for (int c = 0; c < 2; ++c) {
                    const float wet = (c == 0 ? roomLeft[f] : roomRight[f]) * 32768.0f;
                    const float mixed = static_cast<float>(samples[f * 2 + c]) + wet;
                    samples[f * 2 + c] = static_cast<short>(std::lround(std::min(static_cast<float>(SHRT_MAX), std::max(static_cast<float>(SHRT_MIN), mixed))));
                }
            }
        }
    } else if (this->roomWasOn) {
        this->room.reset();
    }
    this->roomWasOn = roomOn;
    this->unlock();
}

bool CSoundMixer::releaseChannel(CSoundChannelMono *releaseChannel) { 
    this->lock();
    if (this->channelList.find(releaseChannel) != this->channelList.end()) {
        this->channelList.unsafe_erase(releaseChannel); 
        if (releaseChannel)
            delete releaseChannel;
        releaseChannel = NULL;
    }
    this->unlock();
    return true; 
};