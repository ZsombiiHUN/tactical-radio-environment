#include "compat.h"

#include "teamspeak/public_errors.h"
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_rare_definitions.h"
#include "ts3_functions.h"

#include "CommandServer.h"

#include "Log.h"

#include "TsFunctions.h"



namespace {
    // Plugin commands from other clients' TRE plugins (tre_win64, or tre_win32 up to TRE 1.2.0). CCommandServer only runs the commands
    // TRE plugins send each other, and with a known sender only those about the sender.
    void handlePluginCommand(const char *const pluginName, const char *const pluginCommand, const bool invokerKnown, const anyID invokerClientID) {
        if (pluginName == nullptr || pluginCommand == nullptr || strstr(pluginName, "tre") == nullptr) {
            return;
        }
        CCommandServer *const server = static_cast<CCommandServer *>(CEngine::getInstance()->getExternalServer());
        if (server != nullptr && CEngine::getInstance()->getGameServer()->getConnected()) {
            server->handleRemoteMessage(pluginCommand, invokerKnown, static_cast<uint32_t>(invokerClientID));
        }
    }
}

//
// Handle a command event (TeamSpeak plugin API before 23: the sender is not known)
//
void ts3plugin_onPluginCommandEvent(uint64 serverConnectionHandlerID, const char* pluginName, const char* pluginCommand) {
    if (!servesTab(serverConnectionHandlerID)) return;
    handlePluginCommand(pluginName, pluginCommand, false, 0);
}

// API Compatibility
// v23
void ts3plugin_onPluginCommandEvent_v23(uint64 serverConnectionHandlerID, const char* pluginName, const char* pluginCommand, anyID invokerClientID, const char* invokerName, const char* invokerUniqueIdentity) {
    if (!servesTab(serverConnectionHandlerID)) return;
    (void) invokerName;
    (void) invokerUniqueIdentity;
    handlePluginCommand(pluginName, pluginCommand, true, invokerClientID);
}
