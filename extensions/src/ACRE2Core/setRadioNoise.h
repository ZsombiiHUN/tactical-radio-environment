#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"

#include "IServer.h"
#include "Engine.h"
#include "SoundEngine.h"

// Receiver noise of a radio whose squelch is held open by jamming (tre_sys_jamming_fnc_noisePFH):
// radio ID, signal quality (below 0 stops it), volume, position x, y, z, world (1) or ear (0), radio setup
// (tre::dsp::packRadioSetup), loudspeaker (1/0). The game repeats it about every second; a radio that is not
// refreshed for a few seconds goes quiet by itself.
RPC_FUNCTION(setRadioNoise) {
    const std::string id = vMessage->getParameterAsString(0);
    const float32_t quality = vMessage->getParameterAsFloat(1);
    const float32_t volume = vMessage->getParameterAsFloat(2);
    const acre::vec3_fp32_t position(vMessage->getParameterAsFloat(3), vMessage->getParameterAsFloat(5), vMessage->getParameterAsFloat(4));
    const bool isWorld = vMessage->getParameterAsInt(6) == 1;
    const float32_t radioSetup = vMessage->getParameterAsFloat(7);
    const bool loudSpeaker = vMessage->getParameterAsInt(8) == 1;

    if (!id.empty()) {
        CEngine::getInstance()->getSoundEngine()->getSoundMixer()->setRadioNoise(id, quality, volume, position, isWorld, radioSetup, loudSpeaker);
    }
    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
