#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"

#include "IServer.h"
#include "Engine.h"
#include "SoundEngine.h"

// Radio background (RadioBackground.h), sent by tre_sys_core_fnc_radioBackgroundPFH whenever something changes and
// at least every 2 seconds: allowed by the settings (1/0), gate open (1/0: no map, dialog, ear ringing, music...),
// gain of the game sound (makes up for the player's own volume settings and earplugs, times the level setting).
RPC_FUNCTION(setRadioBackground) {
    const bool enabled = vMessage->getParameterAsInt(0) == 1;
    const bool open = vMessage->getParameterAsInt(1) == 1;
    const float32_t gain = vMessage->getParameterAsFloat(2);

    CEngine::getInstance()->getSoundEngine()->setRadioBackground(enabled, open, gain);
    // Also a regular check during a transmission, in case TeamSpeak missed telling about a channel change
    CEngine::getInstance()->recheckRadioBackground();
    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
