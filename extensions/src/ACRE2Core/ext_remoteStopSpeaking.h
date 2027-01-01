#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"

#include "IServer.h"
#include "Engine.h"

#include "TextMessage.h"

RPC_FUNCTION(ext_remoteStopSpeaking) {

    /*CTextMessage::formatNewMessage("ext_remoteStartSpeaking",
            "%d,%d,%s,%f,",
            this->getSelf()->getId(),
            this->getSelf()->getCurrentSpeakingType(),
            this->getSelf()->getCurrentRadioId().c_str(),
            this->getSelf()->getCurveScale()
        ) */

    const acre::id_t id = static_cast<acre::id_t>(vMessage->getParameterAsInt(0));

    // Parameters 2 and 3: session and number of this state (TalkerState.h); absent in older plugins
    const bool numbered = vMessage->getParameterCount() > 3;
    if (!CEngine::getInstance()->acceptTalkerState(id, numbered ? vMessage->getParameterAsInt(2) : 0,
            numbered ? vMessage->getParameterAsInt(3) : 0, false)) {
        TRACE("Ignored an old stop of speaking from %d", id);
        return acre::Result::ok;
    }

    CEngine::getInstance()->remoteStopSpeaking(id);

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
