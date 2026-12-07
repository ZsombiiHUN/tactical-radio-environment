#include "CommandServer.h"

#include "TsFunctions.h"

#include "TextMessage.h"
#include "RemoteCommand.h"
#include "Log.h"

#include <cstring>
#include <string>

#include "TS3Client.h"

extern TS3Functions ts3Functions;

acre::Result CCommandServer::initialize(void){
    TRACE("enter");

    return acre::Result::ok;
}

acre::Result CCommandServer::shutdown(void) {
    TRACE("enter");

    return acre::Result::ok;
}


acre::Result CCommandServer::sendMessage(IMessage *msg){
    LOCK(this);
    //LOG("Sending: %s", (const char *)msg->getData());
    ts3Functions.sendPluginCommand((unsigned __int64)ts3Functions.getCurrentServerConnectionHandlerID(),
        (const char *)this->getCommandId(), 
        (const char *)msg->getData(), 
        PluginCommandTarget_CURRENT_CHANNEL, NULL, NULL);
    //LOG("sending [%s], [%s]", this->getCommandId(), msg->getData());

    delete msg;

    UNLOCK(this);

    return acre::Result::ok;
}

acre::Result CCommandServer::handleMessage(unsigned char *data) {
    return this->handleRemoteMessage(reinterpret_cast<const char *>(data), false, 0U);
}

acre::Result CCommandServer::handleRemoteMessage(const char *const data, const bool invokerKnown, const uint32_t invokerId) {
    if (data == nullptr) {
        return acre::Result::error;
    }
    // Only the commands TRE plugins send each other, about their sender (tre::remote)
    if (!tre::remote::accept(data, invokerKnown, invokerId)) {
        TRACE("Ignored plugin command from client %u", invokerId);
        return acre::Result::error;
    }
    CRpcEngine *const rpcEngine = CEngine::getInstance()->getRpcEngine();
    if (rpcEngine == nullptr) {
        return acre::Result::error;
    }
    const size_t length = strlen(data);
    std::string copy(data, length); // CTextMessage takes a mutable buffer
    // runProcedure takes ownership of the message
    return rpcEngine->runProcedure(static_cast<IServer *>(this), new CTextMessage(&copy[0], length));
}


acre::Result CCommandServer::release(void) {
    
    if (this->getCommandId())
        free(this->getCommandId());

    return acre::Result::ok;
}


//
// constructor/destructor foo
// 
CCommandServer::CCommandServer(const acre::id_t id) {
    this->setId(id);
}
CCommandServer::CCommandServer(void) {
    this->setCommandId(nullptr);
    this->setConnected(true);
}
CCommandServer::~CCommandServer() {
    
}
