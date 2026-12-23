#pragma once

#include "CharacterCodes.h"
#include "IRpcFunction.h"
#include "IServer.h"
#include "TextMessage.h"
#include "Engine.h"

#include <string>

RPC_FUNCTION(getVOIPChannelName) {
    // Character codes, as the name can contain commas and any letter (tre_sys_core_fnc_handleGetVOIPChannelName decodes it)
    const std::string name = tre::encodeCharacterCodes(CEngine::getInstance()->getClient()->getChannelName());
    vServer->sendMessage(CTextMessage::formatNewMessage("handleGetVOIPChannelName", "%s", name.c_str()));
    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
