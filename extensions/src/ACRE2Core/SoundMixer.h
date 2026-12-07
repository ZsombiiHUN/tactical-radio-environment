#pragma once

#include "compat.h"

#include "Lockable.h"
#include "SoundMonoChannel.h"
#include "AudioDsp.h"
#include "RadioNoise.h"
#include "ACRE_VECTOR.h"

#include <chrono>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <concurrent_unordered_set.h>

class CSoundMixer : public CLockable {
private:
    concurrency::concurrent_unordered_set<CSoundChannelMono *> channelList;
    tre::dsp::Room room; // shared room sound of the 3D headphone audio
    bool roomWasOn = false;
    std::chrono::steady_clock::time_point lastMix{};
    static thread_local tre::dsp::Room *activeRoomPtr;

    // Receiver noise of jammed radios (setRadioNoise), each on its own channel so it gets the volume and position
    // effects of the radio's other sounds
    struct RadioNoiseSource {
        tre::dsp::ReceiverNoise noise;
        tre::dsp::RadioSetup setup;
        float quality = 0.0f;
        bool loudSpeaker = false;
        CSoundChannelMono *channel = nullptr;
        std::chrono::steady_clock::time_point updated{};
    };
    std::map<std::string, std::unique_ptr<RadioNoiseSource>> radioNoise;
    void feedRadioNoise(int sampleCount);
public:
    CSoundMixer() { };
    ~CSoundMixer() { };
    bool acquireChannel(CSoundChannelMono **returnChannel);
    bool acquireChannel(CSoundChannelMono **returnChannel, int bufferSize);
    bool acquireChannel(CSoundChannelMono **returnChannel, int bufferSize, bool singleShot);

    bool releaseChannel(CSoundChannelMono *releaseChannel);
    void mixDown(short* samples, int sampleCount, int channels, const unsigned int speakerMask);

    // Starts, updates or (quality < 0) stops the receiver noise of a radio. A radio not updated for
    // kRadioNoiseTimeout stops by itself.
    void setRadioNoise(const std::string &id, float quality, float volume, const acre::vec3_fp32_t &position, bool isWorld,
                       float radioSetup, bool loudSpeaker);
    static constexpr std::chrono::milliseconds kRadioNoiseTimeout{2500};

    // The room voices can send to while this thread is mixing (null when the room sound is off).
    static tre::dsp::Room *activeRoom() { return activeRoomPtr; }

};