#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"
#include <sddl.h>

#include "IServer.h"
#include "Engine.h"

#include "TextMessage.h"

RPC_FUNCTION(getClientID) {

    TRACE("enter");

    LOCK(CEngine::getInstance()->getSelf());
    const std::string netId = vMessage->getParameterAsString(0);
    const bool newUnit = netId != CEngine::getInstance()->getSelf()->getNetId();
    CEngine::getInstance()->getSelf()->setNetId(netId);
    CEngine::getInstance()->getExternalServer()->sendMessage(
        CTextMessage::formatNewMessage("ext_handleGetClientID",
            "%d,%s,",
            CEngine::getInstance()->getSelf()->getId(),
            CEngine::getInstance()->getSelf()->getNetId().c_str()
        )
    );
    vServer->sendMessage(CTextMessage::formatNewMessage("handleGetClientID", "%d,%s,bank-%s,", CEngine::getInstance()->getSelf()->getId(), CEngine::getInstance()->getSelf()->getNetId().c_str(), ACRE_VERSION));

    // Speaking before the unit was known, or while changing to another one
    if (newUnit) {
        CEngine::getInstance()->localSpeakingChanged();
    }

    UNLOCK(CEngine::getInstance()->getSelf());

    return acre::Result::ok;
}
public:
inline void setName(const char *const value) final { m_Name = value; }
inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
