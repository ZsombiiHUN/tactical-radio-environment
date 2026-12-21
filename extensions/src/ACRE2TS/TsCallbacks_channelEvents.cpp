#include "compat.h"

#include "teamspeak/public_errors.h"
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_rare_definitions.h"
#include "ts3_functions.h"

#include "Log.h"

#include "TS3Client.h"
#include "TextMessage.h"

#include "Engine.h"
#include "Types.h"

extern TS3Functions ts3Functions;

namespace {
    // Ends what the game still hears from this client. Queued behind the client's own commands on the RPC worker, so a
    // start that is still waiting there cannot bring the transmission back.
    void endTransmission(const anyID clientID) {
        CEngine *const engine = CEngine::getInstance();
        if (engine->getRpcEngine() != nullptr && engine->getGameServer()->getConnected()) {
            engine->getRpcEngine()->runProcedure(engine->getExternalServer(),
                CTextMessage::formatNewMessage("ext_reset", "%d,", static_cast<int>(clientID)));
        }
    }

    // A client changed channel or left the server (newChannelID 0). TRE's commands only reach the talker's own channel,
    // so whoever is no longer in ours cannot tell us that they stopped.
    void clientMoved(const uint64 tab, const anyID clientID, const uint64 oldChannelID, const uint64 newChannelID) {
        if (newChannelID == 0) {
            static_cast<CTS3Client *>(CEngine::getInstance()->getClient())->forgetClient(clientID);
        }
        anyID ownID = 0;
        if (ts3Functions.getClientID(tab, &ownID) == ERROR_ok && clientID == ownID) {
            // We moved: everyone in the channel we left. Leaving the server ends all transmissions on its own.
            anyID *clients = nullptr;
            if (newChannelID != 0 && oldChannelID != newChannelID
                && ts3Functions.getChannelClientList(tab, oldChannelID, &clients) == ERROR_ok && clients != nullptr) {
                for (const anyID *client = clients; *client != 0; ++client) {
                    if (*client != ownID) endTransmission(*client);
                }
                ts3Functions.freeMemory(clients);
            }
        } else {
            uint64 ownChannel = 0;
            if (newChannelID == 0 || (ts3Functions.getChannelOfClient(tab, ownID, &ownChannel) == ERROR_ok
                && newChannelID != ownChannel)) {
                endTransmission(clientID);
            }
        }
        // Someone joined or left (or we moved): may change whether the radio background can go out
        CEngine::getInstance()->recheckRadioBackground();
    }
}

//
// Clients that come, go and change channel
//
void ts3plugin_onClientMoveEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* moveMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    clientMoved(serverConnectionHandlerID, clientID, oldChannelID, newChannelID);
}

void ts3plugin_onClientMoveMovedEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID moverID, const char* moverName, const char* moverUniqueIdentifier, const char* moveMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    clientMoved(serverConnectionHandlerID, clientID, oldChannelID, newChannelID);
}

void ts3plugin_onUpdateChannelEditedEvent(uint64 serverConnectionHandlerID, uint64 channelID, anyID invokerID, const char* invokerName, const char* invokerUniqueIdentifier) {
    if (!servesTab(serverConnectionHandlerID)) return;
    CEngine::getInstance()->getClient()->updateShouldSwitchTS3Channel(true);
    // The codec or its quality may have changed
    CEngine::getInstance()->recheckRadioBackground();
}

void ts3plugin_onClientMoveTimeoutEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* timeoutMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    clientMoved(serverConnectionHandlerID, clientID, oldChannelID, newChannelID);
}

void ts3plugin_onClientKickFromChannelEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName, const char* kickerUniqueIdentifier, const char* kickMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    clientMoved(serverConnectionHandlerID, clientID, oldChannelID, newChannelID);
}

void ts3plugin_onClientKickFromServerEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName, const char* kickerUniqueIdentifier, const char* kickMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    clientMoved(serverConnectionHandlerID, clientID, oldChannelID, 0);
}

void ts3plugin_onClientBanFromServerEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName, const char* kickerUniqueIdentifier, uint64 time, const char* kickMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    clientMoved(serverConnectionHandlerID, clientID, oldChannelID, 0);
}

// Metadata changes: a listener's plugin starts, stops or is replaced by an older one (radio background)
void ts3plugin_onUpdateClientEvent(uint64 serverConnectionHandlerID, anyID clientID, anyID invokerID, const char* invokerName, const char* invokerUniqueIdentifier) {
    if (!servesTab(serverConnectionHandlerID)) return;
    CEngine::getInstance()->recheckRadioBackground();
}
