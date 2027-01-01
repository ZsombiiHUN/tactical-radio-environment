#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"

#include "IServer.h"
#include "Engine.h"

#include "TextMessage.h"

RPC_FUNCTION(ext_remoteStartSpeaking) {

    /*CTextMessage::formatNewMessage("ext_remoteStartSpeaking",
            "%d,%d,%s,%f,",
            this->getSelf()->getId(),
            this->getSelf()->getCurrentSpeakingType(),
            this->getSelf()->getCurrentRadioId().c_str(),
            this->getSelf()->getCurveScale()
        ) */

    const acre::id_t id = static_cast<acre::id_t>(vMessage->getParameterAsInt(0));
    const int32_t languageId = static_cast<acre::id_t>(vMessage->getParameterAsInt(1));
    const  std::string netId = vMessage->getParameterAsString(2);

    const  acre::Speaking speakingType = static_cast<acre::Speaking>(vMessage->getParameterAsInt(3));
    const std::string radio_id = vMessage->getParameterAsString(4);
    const acre::volume_t curveScale = vMessage->getParameterAsFloat(5);
    // Parameter 6, TRE 1.1+: the talker sends their game sound above the voice (radio background); absent means no
    const bool backgroundBand = vMessage->getParameterCount() > 6 && vMessage->getParameterAsInt(6) == 1;
    // Another client cannot speak as our own unit
    if (isOwnUnitClaimedByOther(id, netId)) {
        LOG("Ignored start of speaking from %d as our own unit", id);
        return acre::Result::error;
    }

    // Parameters 7 and 8: session and number of this state (TalkerState.h); absent in older plugins
    const bool numbered = vMessage->getParameterCount() > 8;
    if (!CEngine::getInstance()->acceptTalkerState(id, numbered ? vMessage->getParameterAsInt(7) : 0,
            numbered ? vMessage->getParameterAsInt(8) : 0, true)) {
        TRACE("Ignored an old start of speaking from %d", id);
        return acre::Result::ok;
    }

    CEngine::getInstance()->remoteStartSpeaking(id, languageId, netId, speakingType, radio_id, curveScale, backgroundBand);

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
