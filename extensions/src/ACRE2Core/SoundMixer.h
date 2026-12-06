#pragma once

#include "compat.h"

#include "Lockable.h"
#include "SoundMonoChannel.h"
#include "AudioDsp.h"

#include <chrono>
#include <set>
#include <concurrent_unordered_set.h>

class CSoundMixer : public CLockable {
private:
    concurrency::concurrent_unordered_set<CSoundChannelMono *> channelList;
    tre::dsp::Room room; // shared room sound of the 3D headphone audio
    bool roomWasOn = false;
    std::chrono::steady_clock::time_point lastMix{};
    static thread_local tre::dsp::Room *activeRoomPtr;
public:
    CSoundMixer() { };
    ~CSoundMixer() { };
    bool acquireChannel(CSoundChannelMono **returnChannel);
    bool acquireChannel(CSoundChannelMono **returnChannel, int bufferSize);
    bool acquireChannel(CSoundChannelMono **returnChannel, int bufferSize, bool singleShot);

    bool releaseChannel(CSoundChannelMono *releaseChannel);
    void mixDown(short* samples, int sampleCount, int channels, const unsigned int speakerMask);

    // The room voices can send to while this thread is mixing (null when the room sound is off).
    static tre::dsp::Room *activeRoom() { return activeRoomPtr; }

};