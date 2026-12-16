#pragma once

#include "Macros.h"
#include "PlayerAudio.h"
#include "Singleton.h"
#include "Lockable.h"

#include "SoundEngine.h"
#include "ini_reader.hpp"

class CAcreSettings :
    public TSingleton<CAcreSettings>, public CLockable {
public:
    CAcreSettings();
    ~CAcreSettings();

    acre::Result save();
    acre::Result load();
    acre::Result save(std::string filename);
    acre::Result load(std::string filename);

    DECLARE_MEMBER(std::string, LastVersion);

public:
    std::atomic<float> roomStrength{1.0f};
    std::atomic<float> hrtfStrength{1.0f};
    std::atomic<float> radioNoiseLevel{1.0f};
    std::atomic<float> sidetone{0.0f};
    DECLARE_MEMBER(float, GlobalVolume);
    DECLARE_MEMBER(float, PremixGlobalVolume);

    DECLARE_MEMBER(bool, DisablePosition);
    DECLARE_MEMBER(bool, DisableMuting);
    DECLARE_MEMBER(bool, DisableRadioNoise);
    DECLARE_MEMBER(bool, DisableEnhancedAudio);
    DECLARE_MEMBER(bool, DisableHrtf);
    DECLARE_MEMBER(bool, DisableUnmuteClients);
    DECLARE_MEMBER(bool, DisableTS3ChannelSwitch);

    DECLARE_MEMBER(bool, EnableAudioTest);

    DECLARE_MEMBER(std::string, Path);
};
