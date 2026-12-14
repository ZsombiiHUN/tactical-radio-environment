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
// gain of the game sound (makes up for the player's own volume settings and earplugs, times the level setting), and
// (TRE 1.1.0-rc.2+) one word saying why the gate is closed, for the plugin log, (TRE 1.1.1+) the level setting and
// whether the player is on a vehicle intercom headset (1/0: noise-cancelling microphone, BackgroundShaper).
RPC_FUNCTION(setRadioBackground) {
    const bool enabled = vMessage->getParameterAsInt(0) == 1;
    const bool open = vMessage->getParameterAsInt(1) == 1;
    const float32_t gain = vMessage->getParameterAsFloat(2);
    std::string reason;
    if (vMessage->getParameterCount() > 3) {
        // Shown in the log: keep it a short word of letters
        for (const char c : vMessage->getParameterAsString(3)) {
            if (reason.size() < 24 && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-')) {
                reason += c;
            }
        }
    }

    float32_t level = 0.5f;
    bool headset = false;
    if (vMessage->getParameterCount() > 5) {
        level = vMessage->getParameterAsFloat(4);
        headset = vMessage->getParameterAsInt(5) == 1;
    }

    CEngine::getInstance()->getSoundEngine()->setRadioBackground(enabled, open, gain, reason, level, headset);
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
