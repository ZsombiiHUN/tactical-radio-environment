#include "compat.h"

#include "teamspeak/public_errors.h"
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_rare_definitions.h"
#include "ts3_functions.h"

#include "Log.h"

#include "TS3Client.h"

#include "Engine.h"
#include "Types.h"

//
// Keep radio background eligibility current without changing user mutes
//
void ts3plugin_onClientMoveEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* moveMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    if (newChannelID == 0) static_cast<CTS3Client *>(CEngine::getInstance()->getClient())->forgetClient(clientID);
    // Someone joined or left (or we moved): may change whether the radio background can go out
    CEngine::getInstance()->recheckRadioBackground();
}

void ts3plugin_onClientMoveMovedEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID moverID, const char* moverName, const char* moverUniqueIdentifier, const char* moveMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    if (newChannelID == 0) static_cast<CTS3Client *>(CEngine::getInstance()->getClient())->forgetClient(clientID);
    CEngine::getInstance()->recheckRadioBackground();
}

void ts3plugin_onUpdateChannelEditedEvent(uint64 serverConnectionHandlerID, uint64 channelID, anyID invokerID, const char* invokerName, const char* invokerUniqueIdentifier) {
    if (!servesTab(serverConnectionHandlerID)) return;
    CEngine::getInstance()->getClient()->updateShouldSwitchTS3Channel(true);
    // The codec or its quality may have changed
    CEngine::getInstance()->recheckRadioBackground();
}

// Radio background (CEngine::recheckRadioBackground): other ways clients come and go, and metadata changes (a
// listener's plugin starts, stops or is replaced by an older one)
void ts3plugin_onClientMoveTimeoutEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* timeoutMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    if (newChannelID == 0) static_cast<CTS3Client *>(CEngine::getInstance()->getClient())->forgetClient(clientID);
    CEngine::getInstance()->recheckRadioBackground();
}

void ts3plugin_onClientKickFromChannelEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, anyID kickerID, const char* kickerName, const char* kickerUniqueIdentifier, const char* kickMessage) {
    if (!servesTab(serverConnectionHandlerID)) return;
    CEngine::getInstance()->recheckRadioBackground();
}

void ts3plugin_onUpdateClientEvent(uint64 serverConnectionHandlerID, anyID clientID, anyID invokerID, const char* invokerName, const char* invokerUniqueIdentifier) {
    if (!servesTab(serverConnectionHandlerID)) return;
    CEngine::getInstance()->recheckRadioBackground();
}
