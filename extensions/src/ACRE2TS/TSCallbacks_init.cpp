#include "compat.h"

#include "Log.h"
#include "Engine.h"
#include "TS3Client.h"
#include "CommandServer.h"
#include "TS3Client.h"
#include "helpers.h"

#include "TsFunctions.h"

// Test builds can set ACRE_PIPE_SUFFIX so they never meet a real game or TeamSpeak instance.
#ifndef ACRE_PIPE_SUFFIX
#define ACRE_PIPE_SUFFIX ""
#endif

#define FROM_PIPENAME   "\\\\.\\pipe\\tre_comm_pipe_fromTS" ACRE_PIPE_SUFFIX
#define TO_PIPENAME     "\\\\.\\pipe\\tre_comm_pipe_toTS" ACRE_PIPE_SUFFIX

extern TS3Functions ts3Functions;

extern "C" {
    // API Compatibility
    // v23
    uint8_t onPluginCommandEvent_v23;
}

//
// TS3 API Intializers
//

const char* ts3plugin_name() {
    return ACRE_NAME;
}
const char* ts3plugin_version() {
    return ACRE_VERSION;
}
int ts3plugin_apiVersion() {
    const int32_t api = getTSAPIVersion();

    // API Compatibility
    // v23
    onPluginCommandEvent_v23 = (api < 23) ? 0 : 1;

    return api;
}
const char* ts3plugin_author() {
    return ACRE_TEAM_URL;
}
const char* ts3plugin_description() {
    return ACRE_DESC;
}
void ts3plugin_setFunctionPointers(const struct TS3Functions funcs) {
    ts3Functions = funcs;
}

char *pluginID = NULL;
//
// Register the command engine - Seems to be called before ts3plugin_init in 3.1
//
void ts3plugin_registerPluginID(const char* commandID) {

    pluginID = _strdup(commandID);
    //LOG("Registered: [%s]", str);
    if (CEngine::getInstance() != NULL) {
        if (((CCommandServer *)CEngine::getInstance()->getExternalServer()) != NULL) {
            ((CCommandServer *)CEngine::getInstance()->getExternalServer())->setCommandId(pluginID);
        }
    }
}


//
// Init
//
int ts3plugin_init() {
    CEngine::getInstance()->initialize(new CTS3Client(), new CCommandServer(), FROM_PIPENAME, TO_PIPENAME);

    // if PluginID was already loaded.
    if (pluginID != NULL) ((CCommandServer *)CEngine::getInstance()->getExternalServer())->setCommandId(pluginID);
    if (ts3Functions.getCurrentServerConnectionHandlerID()) {
        // we are activating while connected, call it
        // virtualize a connect event
        ts3plugin_onConnectStatusChangeEvent(ts3Functions.getCurrentServerConnectionHandlerID(), STATUS_CONNECTION_ESTABLISHED, NULL);
    }


    return 0;
}

//
// server connect/disconnect
//
void ts3plugin_currentServerConnectionChanged(uint64 serverConnectionHandlerID) {
    //TRACE("currentServerConnectionChanged %llu (%llu)", (long long unsigned int)serverConnectionHandlerID, (long long unsigned int)ts3Functions.getCurrentServerConnectionHandlerID());
}

// The server tab TRE was started on (0 = not started). Other tabs connecting, failing to connect or being closed
// must not stop TRE: that closed the game pipe for good while the player's own tab stayed on its server.
static uint64 servingTab = 0;

static bool tabConnected(const uint64 tab) {
    int status = STATUS_DISCONNECTED;
    return (tab != 0) && (ts3Functions.getConnectionStatus != nullptr)
        && (ts3Functions.getConnectionStatus(tab, &status) == ERROR_ok) && (status == STATUS_CONNECTION_ESTABLISHED);
}

void ts3plugin_onConnectStatusChangeEvent(uint64 id, int status, unsigned int err) {

    if ((status == STATUS_DISCONNECTED) && (servingTab != 0) && (id != servingTab)) {
        LOG("Server tab %llu disconnected, TRE stays on tab %llu", static_cast<unsigned long long>(id),
            static_cast<unsigned long long>(servingTab));
        return;
    }

    if (status == STATUS_CONNECTION_ESTABLISHED) {


        //
        // set ID on every new connection
        acre::id_t clientId = 0;
        ts3Functions.getClientID(ts3Functions.getCurrentServerConnectionHandlerID(), (anyID *)&clientId);
        CEngine::getInstance()->getSelf()->setId(clientId);

        // subscribe to all channels to receive event
        ts3Functions.requestChannelSubscribeAll(ts3Functions.getCurrentServerConnectionHandlerID(), NULL);
        if (CEngine::getInstance()->getClient()->getState() != acre::State::running) {
            CEngine::getInstance()->getClient()->start(static_cast<acre::id_t>(id));
            servingTab = id;
        }
    } else if (status == STATUS_DISCONNECTED) {
        if (CEngine::getInstance()->getClient()->getState() != acre::State::stopped  && CEngine::getInstance()->getClient()->getState() != acre::State::stopping) {
            CEngine::getInstance()->getClient()->stop();
        }
        servingTab = 0;
        // Still on a server in the selected tab (another tab than the one that just left): carry on there
        const uint64 current = ts3Functions.getCurrentServerConnectionHandlerID();
        if ((current != id) && tabConnected(current)) {
            LOG("Server tab %llu disconnected, TRE moves to tab %llu", static_cast<unsigned long long>(id),
                static_cast<unsigned long long>(current));
            ts3plugin_onConnectStatusChangeEvent(current, STATUS_CONNECTION_ESTABLISHED, 0);
        }
    }
}

//
// Shutdown
//
void ts3plugin_onPlaybackShutdownCompleteEvent(uint64) {

}

void ts3plugin_shutdown() {
    if (CEngine::getInstance()->getClient()->getState() != acre::State::stopped && CEngine::getInstance()->getClient()->getState() != acre::State::stopping) {
        CEngine::getInstance()->getClient()->stop();
    }
    CEngine::getInstance()->stop();
    servingTab = 0;
}
