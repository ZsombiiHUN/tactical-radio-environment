#pragma once

#include "compat.h"
#include "IRpcFunction.h"
#include "Types.h"
#include "Engine.h"

RPC_FUNCTION(ext_reset) {
    const acre::id_t id = vMessage->getParameterAsInt(0);

    // A peer disconnected from their game. Only their transmission ends here.
    CEngine::getInstance()->remoteStopSpeaking(id);

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
