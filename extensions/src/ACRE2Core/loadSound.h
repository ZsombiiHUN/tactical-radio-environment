#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"

#include "IServer.h"
#include "Engine.h"

#include "TextMessage.h"

RPC_FUNCTION(loadSound) {
    const std::string id = vMessage->getParameterAsString(0);
    const int32_t currentCount = vMessage->getParameterAsInt(1);
    const int32_t totalCount = vMessage->getParameterAsInt(2);

    const std::string content = vMessage->getParameterAsString(3);
    const auto result = CEngine::getInstance()->getSoundPlayback()->buildSound(id, content, currentCount, totalCount);
    if (content.empty()) {
        vServer->sendMessage(CTextMessage::formatNewMessage("handleLoadedSound", "%s,%s", id.c_str(),
            result == acre::Result::ok ? "1" : "0"));
    }

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
