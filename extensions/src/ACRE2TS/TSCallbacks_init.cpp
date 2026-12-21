#include "compat.h"

#include "Log.h"
#include "Engine.h"
#include "TS3Client.h"
#include "CommandServer.h"
#include "TS3Client.h"
#include "helpers.h"

#include "TsFunctions.h"
#include <atomic>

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

// The server tab TRE was started on (0 = not started). Other tabs connecting, failing to connect or being closed
// must not stop TRE: that closed the game pipe for good while the player's own tab stayed on its server.
static std::atomic<uint64> servingTab{0};

uint64 treServer() {
    return servingTab.load();
}

static bool tabConnected(const uint64 tab) {
    int status = STATUS_DISCONNECTED;
    return (tab != 0) && (ts3Functions.getConnectionStatus != nullptr)
        && (ts3Functions.getConnectionStatus(tab, &status) == ERROR_ok) && (status == STATUS_CONNECTION_ESTABLISHED);
}

static void stopServing() {
    IClient *const client = CEngine::getInstance()->getClient();
    if (client->getState() != acre::State::stopped && client->getState() != acre::State::stopping) {
        client->stop();
    }
    servingTab = 0;
}

// Runs TRE on a tab that is on its server, instead of the tab it ran on before. False if the tab cannot be used; TRE
// then stays where it is.
static bool serveTab(const uint64 tab) {
    anyID clientId = 0;
    if (tab == 0 || ts3Functions.getClientID(tab, &clientId) != ERROR_ok || clientId == 0) {
        return false;
    }
    const uint64 previous = treServer();
    if (previous == tab) {
        return true;
    }
    if (previous != 0) {
        LOG("TRE moves from server tab %llu to tab %llu", static_cast<unsigned long long>(previous),
            static_cast<unsigned long long>(tab));
        stopServing();
    }
    uint64 expected = 0;
    if (!servingTab.compare_exchange_strong(expected, tab)) {
        return false;
    }
    CEngine::getInstance()->getSelf()->setId(clientId);
    ts3Functions.requestChannelSubscribeAll(tab, nullptr);
    CEngine::getInstance()->getClient()->start(static_cast<acre::id_t>(tab));
    return true;
}

// Until the game connects, TRE follows the selected tab. After that it stays: browsing another tab during a mission
// must not cut the radios. The player can still move it (useTab).
static bool mayFollowSelection() {
    return treServer() == 0 || !CEngine::getInstance()->getGameServer()->getConnected();
}

bool useTab(const uint64 tab) {
    return tabConnected(tab) && serveTab(tab);
}

void ts3plugin_currentServerConnectionChanged(uint64 serverConnectionHandlerID) {
    if (!servesTab(serverConnectionHandlerID) && mayFollowSelection()) {
        useTab(serverConnectionHandlerID);
    }
}

void ts3plugin_onConnectStatusChangeEvent(uint64 id, int status, unsigned int err) {

    if (status == STATUS_CONNECTION_ESTABLISHED) {
        // A new tab is selected before it reaches its server
        if (treServer() == 0 || (id == ts3Functions.getCurrentServerConnectionHandlerID() && mayFollowSelection())) {
            serveTab(id);
        }
    } else if (status == STATUS_DISCONNECTED && servesTab(id)) {
        stopServing();
        // Still on a server in the selected tab (another tab than the one that just left): carry on there
        const uint64 current = ts3Functions.getCurrentServerConnectionHandlerID();
        if ((current != id) && tabConnected(current)) {
            LOG("Server tab %llu disconnected, TRE moves to tab %llu", static_cast<unsigned long long>(id),
                static_cast<unsigned long long>(current));
            serveTab(current);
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
