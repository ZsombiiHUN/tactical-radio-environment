#pragma once
#include "IRpcFunction.h"
#include "Engine.h"
#include "TextMessage.h"
#include "Log.h"

RPC_FUNCTION(setSelectableVoiceCurve) {
    const float32_t voiceCurveScale = vMessage->getParameterAsFloat(0);
    //LOG("VOICE MODEL: %d VOICE CURVE: %f", voiceModel, voiceCurveScale);
    // Kept even when the way back to the game is not open yet: the game sends this as soon as it has connected
    LOCK(CEngine::getInstance()->getSelf());
    CEngine::getInstance()->getSelf()->setSelectableCurveScale(voiceCurveScale);
    if (CEngine::getInstance()->getGameServer()->getConnected()) {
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
