#pragma once
#include "IRpcFunction.h"
#include "IServer.h"
#include "TextMessage.h"

RPC_FUNCTION(getPluginVersion) {

    const bool conflict = GetModuleHandleW(L"acre2_win64.dll") || GetModuleHandleW(L"acre2_win32.dll");
    vServer->sendMessage(CTextMessage::formatNewMessage("handleGetPluginVersion", "%s%s", ACRE_VERSION, conflict ? ",acre2" : ""));

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
