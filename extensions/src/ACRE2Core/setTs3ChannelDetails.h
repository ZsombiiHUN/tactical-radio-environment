#pragma once

#include "CharacterCodes.h"
#include "IRpcFunction.h"
#include "Log.h"
#include "TextMessage.h"
#include "Engine.h"

#include <sstream>

RPC_FUNCTION(setTs3ChannelDetails) {
    // Channel name, channel password and server name, each as character codes (tre_sys_io_fnc_ts3ChannelMove)
    std::vector<std::string> details(3);
    for (uint32_t i = 0; i < details.size(); ++i) {
        if (!tre::decodeCharacterCodes(vMessage->getParameterAsString(i), details[i])) {
            LOG("Channel switch: parameter %u is not valid text, staying in this channel", i);
            return acre::Result::error;
        }
    }

    CEngine::getInstance()->getClient()->updateTs3ChannelDetails(details);
    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
