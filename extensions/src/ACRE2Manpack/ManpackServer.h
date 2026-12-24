#pragma once

#include "compat.h"

#include "Engine.h"
#include "IServer.h"
#include "RemoteCommand.h"
#include "TextMessage.h"

#include "ManpackClient.h"

#include <atomic>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>

// The other players' TRE plugins, reached through Manpack's plugin messages.
class CManpackServer : public IServer {
public:
    acre::Result initialize() final { return acre::Result::ok; }
    acre::Result shutdown() final { return acre::Result::ok; }
    acre::Result release() final { return acre::Result::ok; }

    // To everyone in the channel. Takes ownership of the message.
    acre::Result sendMessage(IMessage *const msg) final {
        const std::unique_ptr<IMessage> message(msg);
        if (message == nullptr) {
            return acre::Result::error;
        }
        const char *const text = reinterpret_cast<const char *>(message->getData());
        // The game counts its own player among the speakers too, and only marks the radio as free again when their
        // transmission ends there (fnc_remoteStopSpeaking). Manpack does not send our messages back to us.
        const std::string_view command(text);
        if (command.rfind("ext_remoteStartSpeaking:", 0) == 0 || command.rfind("ext_remoteStopSpeaking:", 0) == 0) {
            handleMessage(CEngine::getInstance()->getSelf()->getId(), text, command.size());
        }
        return manpack->send_message(manpack, nullptr, 0, text, strlen(text)) ? acre::Result::ok : acre::Result::error;
    }

    // Only messages with a known sender are accepted
    acre::Result handleMessage(unsigned char *const) final { return acre::Result::error; }

    acre::Result handleMessage(const ManpackClientId from, const void *const data, const size_t length) {
        std::string text(static_cast<const char *>(data), length);
        // Only the commands TRE plugins send each other, about their sender (tre::remote)
        CRpcEngine *const rpcEngine = CEngine::getInstance()->getRpcEngine();
        if (text.find('\0') != std::string::npos || !tre::remote::accept(text.c_str(), true, from) || rpcEngine == nullptr) {
            return acre::Result::error;
        }
        // runProcedure takes ownership of the message
        return rpcEngine->runProcedure(this, new CTextMessage(&text[0], text.size()));
    }

    void setConnected(const bool value) final { m_connected = value; }
    bool getConnected() const final { return m_connected; }
    void setId(const acre::id_t value) final { m_id = value; }
    acre::id_t getId() const final { return m_id; }

private:
    std::atomic<bool> m_connected{true};
    std::atomic<acre::id_t> m_id{0};
};
