#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"

#include "IServer.h"
#include "Engine.h"

#include "TextMessage.h"

RPC_FUNCTION(ext_handleGetClientID) {
    const std::string netId = vMessage->getParameterAsString(1);
    if (netId.empty()) {
        return acre::Result::error;
    }
    // Another client claiming our own unit would take over our TeamSpeak ID in the game: only we speak for it
    if (isOwnUnitClaimedByOther(static_cast<acre::id_t>(vMessage->getParameterAsInt(0)), netId)) {
        LOG("Ignored a client ID message from %d about our own unit", vMessage->getParameterAsInt(0));
        return acre::Result::error;
    }
    CEngine::getInstance()->getGameServer()->sendMessage(
        CTextMessage::formatNewMessage("handleGetClientID",
            "%d,%s,",
            vMessage->getParameterAsInt(0),
            netId.c_str()
        )
    );
    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
