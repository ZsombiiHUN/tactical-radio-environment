#pragma once

#include "IRpcFunction.h"
#include "Log.h"
#include "AcreSettings.h"
#include "Engine.h"
#include "SoundEngine.h"

RPC_FUNCTION(setSetting) {
    const std::string name = vMessage->getParameterAsString(0);
    float32_t value = vMessage->getParameterAsFloat(1);
    value = round(value * 100.0f) / 100.0f;

    if (name == "globalVolume") {
        if (CAcreSettings::getInstance()->getGlobalVolume() != value) {
            CAcreSettings::getInstance()->setGlobalVolume(value);
        }
    } else if (name == "premixGlobalVolume") {
        if (CAcreSettings::getInstance()->getPremixGlobalVolume() != value) {
            CAcreSettings::getInstance()->setPremixGlobalVolume(value);
        }
    } else if (name == "roomStrength") {
        CAcreSettings::getInstance()->roomStrength = tre::dsp::unitLevel(value);
    } else if (name == "hrtfStrength") {
        CAcreSettings::getInstance()->hrtfStrength = tre::dsp::unitLevel(value);
    } else if (name == "radioNoiseLevel") {
        CAcreSettings::getInstance()->radioNoiseLevel = tre::dsp::unitLevel(value);
    } else if (name == "monitorEar") {
        CEngine::getInstance()->getSoundEngine()->monitorEar = value < 0 ? -1 : (value > 0 ? 1 : 0);
    } else if (name == "sidetone") {
        CAcreSettings::getInstance()->sidetone = tre::dsp::unitLevel(value);
    } else if (name == "disableEnhancedAudio") {
        if (CAcreSettings::getInstance()->getDisableEnhancedAudio() != (value != 1)) {
            CAcreSettings::getInstance()->setDisableEnhancedAudio(value != 1);
        }
    } else if (name == "disableHrtf") {
        if (CAcreSettings::getInstance()->getDisableHrtf() != (value != 1)) {
            CAcreSettings::getInstance()->setDisableHrtf(value != 1);
        }
    } else if (name == "disableUnmuteClients") {
        if (CAcreSettings::getInstance()->getDisableUnmuteClients() != (value != 1)) {
            CAcreSettings::getInstance()->setDisableUnmuteClients(value != 1);
        }
    } else if (name == "disableTS3ChannelSwitch") {
        if (CAcreSettings::getInstance()->getDisableTS3ChannelSwitch() != (value != 1)) {
            CAcreSettings::getInstance()->setDisableTS3ChannelSwitch(value != 1);
        }
    } else if (name == "disableRadioNoise") {
        if (CAcreSettings::getInstance()->getDisableRadioNoise() != (value != 1)) {
            CAcreSettings::getInstance()->setDisableRadioNoise(value != 1);
        }
    } else {
        LOG("Setting [%s] failed to change to [%f]", name.c_str(), value);
        return acre::Result::error;
    }

    LOG("Setting [%s] set to [%f]", name.c_str(), value);
    CAcreSettings::getInstance()->save();
    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
