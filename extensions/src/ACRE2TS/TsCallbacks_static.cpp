#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Engine.h"
#include "Player.h"


#include "TS3Client.h"
#include "TsFunctions.h"
#include "TrePresence.h"

#ifdef USE_ACRE2UI
    #include "UiEngine.hpp"
#endif

#include "Log.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

extern TS3Functions ts3Functions;

namespace {
    enum TreMenu {
        TRE_MENU_CHECK_CHANNEL = 1, // context menu of a channel
        TRE_MENU_CHECK_MY_CHANNEL,  // Plugins menu: the channel you are in
        TRE_MENU_USE_TAB            // Plugins menu: run TRE on the selected server tab
    };

    tre::presence::Peer readPeer(const uint64 serverConnectionHandlerID, const anyID clientID) {
        char *metaData = nullptr;
        if (ts3Functions.getClientVariableAsString(serverConnectionHandlerID, clientID, CLIENT_META_DATA, &metaData) != ERROR_ok) {
            return tre::presence::Peer{};
        }
        const tre::presence::Peer peer = tre::presence::parsePeer(metaData);
        ts3Functions.freeMemory(metaData);
        return peer;
    }

    // Prints who in the channel has TRE to the chat tab.
    void reportChannel(const uint64 serverConnectionHandlerID, const uint64 channelID) {
        anyID *clients = nullptr;
        if (ts3Functions.getChannelClientList(serverConnectionHandlerID, channelID, &clients) != ERROR_ok || clients == nullptr) {
            ts3Functions.printMessageToCurrentTab("TRE check: could not read who is in this channel. If it is not your channel, subscribe to it first.");
            return;
        }
        std::vector<std::pair<std::string, tre::presence::Peer>> peers;
        for (anyID *client = clients; *client != 0; ++client) {
            char *nickname = nullptr;
            std::string name = "?";
            if (ts3Functions.getClientVariableAsString(serverConnectionHandlerID, *client, CLIENT_NICKNAME, &nickname) == ERROR_ok) {
                name = nickname;
                ts3Functions.freeMemory(nickname);
            }
            peers.emplace_back(name, readPeer(serverConnectionHandlerID, *client));
        }
        ts3Functions.freeMemory(clients);

        std::string channelName = "this channel";
        char *name = nullptr;
        if (ts3Functions.getChannelVariableAsString(serverConnectionHandlerID, channelID, CHANNEL_NAME, &name) == ERROR_ok) {
            channelName = name;
            ts3Functions.freeMemory(name);
        }
        for (const std::string &line : tre::presence::channelReport(channelName, peers, ACRE_VERSION)) {
            ts3Functions.printMessageToCurrentTab(line.c_str());
        }
    }

    PluginMenuItem *menuItem(const PluginMenuType type, const int id, const char *const text) {
        PluginMenuItem *item = static_cast<PluginMenuItem *>(malloc(sizeof(PluginMenuItem)));
        if (item != nullptr) {
            item->type = type;
            item->id = id;
            strncpy_s(item->text, PLUGIN_MENU_BUFSZ, text, _TRUNCATE);
            item->icon[0] = '\0';
        }
        return item;
    }
}

const char* ts3plugin_commandKeyword() {
    return ACRE_COMMAND_KEYWORD;
}
int ts3plugin_requestAutoload() {
    return 1;
}

const char* ts3plugin_infoTitle() {
    return ACRE_NAME;
}

// TeamSpeak's info panel: whether the selected client has TRE, its version, whether it is in Arma.
void ts3plugin_infoData(uint64 serverConnectionHandlerID, uint64 id, enum PluginItemType type, char** data) {
    *data = nullptr;
    if (type != PLUGIN_CLIENT) {
        return;
    }
    anyID myID = 0;
    const bool isSelf = ts3Functions.getClientID(serverConnectionHandlerID, &myID) == ERROR_ok && myID == static_cast<anyID>(id);
    const std::string text = tre::presence::infoText(readPeer(serverConnectionHandlerID, static_cast<anyID>(id)), ACRE_VERSION, isSelf);
    *data = static_cast<char *>(malloc(text.size() + 1));
    if (*data != nullptr) {
        memcpy(*data, text.c_str(), text.size() + 1);
    }
}

void ts3plugin_freeMemory(void* data) {
    free(data);
}

// "Check who has TRE" in the channel context menu and in the Plugins menu, "Use TRE on this server tab" in the latter.
void ts3plugin_initMenus(struct PluginMenuItem*** menuItems, char** menuIcon) {
    *menuIcon = nullptr;
    *menuItems = static_cast<PluginMenuItem **>(malloc(4 * sizeof(PluginMenuItem *)));
    if (*menuItems == nullptr) {
        return;
    }
    (*menuItems)[0] = menuItem(PLUGIN_MENU_TYPE_CHANNEL, TRE_MENU_CHECK_CHANNEL, "Check who has TRE");
    (*menuItems)[1] = menuItem(PLUGIN_MENU_TYPE_GLOBAL, TRE_MENU_CHECK_MY_CHANNEL, "Check who has TRE in my channel");
    (*menuItems)[2] = menuItem(PLUGIN_MENU_TYPE_GLOBAL, TRE_MENU_USE_TAB, "Use TRE on this server tab");
    (*menuItems)[3] = nullptr;
    if ((*menuItems)[0] == nullptr || (*menuItems)[1] == nullptr || (*menuItems)[2] == nullptr) {
        free((*menuItems)[0]);
        free((*menuItems)[1]);
        free((*menuItems)[2]);
        free(*menuItems);
        *menuItems = nullptr;
    }
}

void ts3plugin_onMenuItemEvent(uint64 serverConnectionHandlerID, enum PluginMenuType type, int menuItemID, uint64 selectedItemID) {
    if (menuItemID == TRE_MENU_CHECK_CHANNEL && type == PLUGIN_MENU_TYPE_CHANNEL) {
        reportChannel(serverConnectionHandlerID, selectedItemID);
    } else if (menuItemID == TRE_MENU_CHECK_MY_CHANNEL) {
        anyID myID = 0;
        uint64 channelID = 0;
        if (ts3Functions.getClientID(serverConnectionHandlerID, &myID) != ERROR_ok
            || ts3Functions.getChannelOfClient(serverConnectionHandlerID, myID, &channelID) != ERROR_ok || channelID == 0) {
            ts3Functions.printMessageToCurrentTab("TRE check: connect to a TeamSpeak server first.");
            return;
        }
        reportChannel(serverConnectionHandlerID, channelID);
    } else if (menuItemID == TRE_MENU_USE_TAB) {
        ts3Functions.printMessageToCurrentTab(useTab(serverConnectionHandlerID)
            ? "TRE now runs on this server tab." : "TRE: connect this tab to a TeamSpeak server first.");
    }
}

// add plugin configuration crap
int ts3plugin_offersConfigure() {
    return PLUGIN_OFFERS_NO_CONFIGURE;
}
void ts3plugin_configure(void* handle, void* qParentWidget) {

}

int ts3plugin_onServerErrorEvent(uint64 serverConnectionHandlerID, const char* errorMessage, unsigned int error, const char* returnCode, const char* extraMessage) {
    CEngine *const engine = CEngine::getInstance();
    if (returnCode != nullptr && engine != nullptr && engine->getClient() != nullptr
        && static_cast<CTS3Client *>(engine->getClient())->onServerReply(returnCode, error)) {
        return 1; // handled, TeamSpeak shows no error
    }
    return 0;  /* If no plugin return code was used, the return value of this function is ignored */
}
