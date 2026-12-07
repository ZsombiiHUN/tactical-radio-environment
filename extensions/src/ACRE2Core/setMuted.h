#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"

#include "IRpcFunction.h"
#include "Engine.h"
#include "TextMessage.h"



RPC_FUNCTION(setMuted) {
    // Pairs of client ID and mute state; an unpaired last value is ignored
    const uint32_t count = vMessage->getParameterCount();
    for (uint32_t index = 0; index + 1 < count; index += 2) {
        const acre::id_t id = static_cast<acre::id_t>(vMessage->getParameterAsInt(index));
        const bool status = vMessage->getParameterAsInt(index + 1) != 0;
        CEngine::getInstance()->getClient()->setMuted(id, status);
    }

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
