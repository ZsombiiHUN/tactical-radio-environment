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
    thread_local std::vector<short> voiceBuffer;
    thread_local std::vector<short> mixBuffer;
    if (sampleCount <= 0 || channels <= 0) {
        return;
    }
    monoBuffer.resize(static_cast<size_t>(sampleCount));
    voiceBuffer.resize(static_cast<size_t>(sampleCount));
    mixBuffer.resize(static_cast<size_t>(sampleCount) * static_cast<size_t>(channels));
    short *monoSamples = monoBuffer.data();
    short *mixSamples = mixBuffer.data();
    CSoundChannelMono *channel;
    CSoundMonoEffect *monoEffect;
    CSoundMixdownEffect *mixdownEffect;
    // Finished one-shot sounds, released after the loop (reused: a std::set here allocated on every audio tick)
    thread_local std::vector<CSoundChannelMono *> cleanUp;
    cleanUp.clear();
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
    this->feedRadioNoise(sampleCount);
    for (auto it = channelList.begin(); it != channelList.end(); ++it) {
        memset(monoSamples, 0x00, sampleCount*sizeof(short) );
        memset(mixSamples, 0x00, sampleCount*channels*sizeof(short) );
        channel = (CSoundChannelMono *)*it;
        channel->lock();
        if (channel->GetCurrentBufferSize() > 0) {
            
            std::fill(voiceBuffer.begin(), voiceBuffer.end(), static_cast<short>(0));
            channel->Out(monoSamples, sampleCount, voiceBuffer.data());
            for (int i = 0; i < 8; ++i) {
                monoEffect = channel->getEffectInsert(i);
                if (monoEffect) {
                    monoEffect->lock();
                    monoEffect->process(monoSamples, sampleCount, voiceBuffer.data());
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
                cleanUp.push_back(channel);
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
        const float strength = CAcreSettings::getInstance()->roomStrength.load();
        if (this->room.process(roomLeft.data(), roomRight.data(), sampleCount)) {
            for (int f = 0; f < sampleCount; ++f) {
                for (int c = 0; c < 2; ++c) {
                    const float wet = tre::dsp::roomLevel(c == 0 ? roomLeft[f] : roomRight[f], strength) * 32768.0f;
                    const float mixed = static_cast<float>(samples[f * 2 + c]) + wet;
                    samples[f * 2 + c] = tre::dsp::toShort(mixed);
                }
            }
        }
    } else if (this->roomWasOn) {
        this->room.reset();
    }
    this->roomWasOn = roomOn;
    this->unlock();
}

void CSoundMixer::setRadioNoise(const std::string &id, const float quality, const float volume, const acre::vec3_fp32_t &position,
                                const bool isWorld, const float radioSetup, const bool loudSpeaker) {
    this->lock();
    auto found = this->radioNoise.find(id);
    if (quality < 0.0f || CAcreSettings::getInstance()->getDisableRadioNoise()) {
        if (found != this->radioNoise.end()) {
            this->releaseChannel(found->second->channel);
            this->radioNoise.erase(found);
        }
        this->unlock();
        return;
    }
    if (found == this->radioNoise.end()) {
        // Radio noise switched off: nothing to play, and no entry the game keeps alive by refreshing it
        if (CAcreSettings::getInstance()->getDisableRadioNoise()) {
            this->unlock();
            return;
        }
        auto source = std::make_unique<RadioNoiseSource>();
        // Room for a few audio callbacks; filled one callback ahead (feedRadioNoise)
        if (!this->acquireChannel(&source->channel, 4800 * 2, false) || source->channel == nullptr) {
            static bool logged = false;
            if (!logged) {
                logged = true;
                LOG("setRadioNoise: no sound channel for the receiver noise of %s", id.c_str());
            }
            this->unlock();
            return;
        }
        source->channel->setEffectInsert(0, "acre_volume");
        source->channel->setMixdownEffectInsert(0, "acre_positional");
        found = this->radioNoise.emplace(id, std::move(source)).first;
    }
    RadioNoiseSource &source = *found->second;
    const tre::dsp::RadioSetup setup = tre::dsp::unpackRadioSetup(radioSetup);
    if (setup != source.setup) {
        source.noise.reset();
    }
    source.setup = setup;
    source.quality = quality;
    source.loudSpeaker = loudSpeaker;
    source.updated = std::chrono::steady_clock::now();

    CSoundChannelMono *const channel = source.channel;
    channel->lock();
    channel->getEffectInsert(0)->setParam("volume", volume);
    CSoundMixdownEffect *const positional = channel->getMixdownEffectInsert(0);
    positional->setParam("speakerPosX", position.x);
    positional->setParam("speakerPosY", position.y);
    positional->setParam("speakerPosZ", position.z);
    positional->setParam("headVectorX", 0.0f);
    positional->setParam("headVectorY", 1.0f);
    positional->setParam("headVectorZ", 0.0f);
    if (isWorld) {
        positional->setParam("isWorld", 0x00000001);
        positional->setParam("speakingType", static_cast<float32_t>(acre::Speaking::radio));
    } else {
        positional->setParam("isWorld", 0x00000000);
    }
    channel->unlock();
    this->unlock();
}

// Called by mixDown with the mixer locked: renders one callback of noise into each radio's channel, and drops radios
// the game stopped updating (game closed, radio removed)
void CSoundMixer::feedRadioNoise(const int sampleCount) {
    if (this->radioNoise.empty()) {
        return;
    }
    thread_local std::vector<float> noiseBuffer;
    thread_local std::vector<short> noiseSamples;
    noiseBuffer.resize(static_cast<size_t>(sampleCount));
    noiseSamples.resize(static_cast<size_t>(sampleCount));
    const float noiseLevel = CAcreSettings::getInstance()->radioNoiseLevel.load();
    const bool noiseOn = !CAcreSettings::getInstance()->getDisableRadioNoise();
    const auto now = std::chrono::steady_clock::now();
    for (auto it = this->radioNoise.begin(); it != this->radioNoise.end();) {
        RadioNoiseSource &source = *it->second;
        if (now - source.updated > kRadioNoiseTimeout) {
            this->releaseChannel(source.channel);
            it = this->radioNoise.erase(it);
            continue;
        }
        if (noiseOn) {
            source.noise.process(noiseBuffer.data(), sampleCount, source.quality, source.setup, source.loudSpeaker);
            for (int i = 0; i < sampleCount; ++i) {
                const float clamped = std::min(1.0f, std::max(-1.0f, noiseBuffer[static_cast<size_t>(i)]));
                noiseSamples[static_cast<size_t>(i)] = tre::dsp::toShort(clamped * noiseLevel * 32767.0f);
            }
            source.channel->lock();
            source.channel->In(noiseSamples.data(), sampleCount, 1);
            source.channel->unlock();
        }
        ++it;
    }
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