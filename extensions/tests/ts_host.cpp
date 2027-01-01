// Minimal stand-in for the TeamSpeak client: loads an ACRE2 TS plugin DLL with stub TS functions,
// so the plugin's pipe server can be tested without TeamSpeak. Not connected to any TS server.
// Usage: ts_host.exe <plugin.dll> <seconds> <config dir> [--channel <codec> <quality> <listener meta data|->]
//
// With --channel the host pretends to be in a TeamSpeak channel (for the radio background test,
// test_background_e2e.py): own client ID 1 in channel 7 with the given codec and quality, and client 2 in it whose
// meta data is the given text ("-" for none: a client without TRE; "\n" written as \n). It then reads commands from
// stdin, one per line, until "quit" or the time is up:
//   capture <ms> <out.raw>       microphone blocks (10 ms, 48 kHz mono, a quiet 300 Hz hum) through the plugin's
//                                capture hook in real time; what TeamSpeak would send goes to out.raw (16-bit)
//   playback <client> <in.raw>   in.raw (16-bit mono 48 kHz) as voice of that client through the playback hook
//   command <text>               a plugin command from the peer's TRE plugin (64-bit TeamSpeak)
//   command-from <plugin> <text> a plugin command from the peer's plugin with that name
//   leave / timeout / kick / ban <client>   that client is gone from the server
//   move <client> <channel>      that client (or our own) goes from channel 7 to another channel
//   refuse-unmutes <0|1>         the server answers unmute requests with an error, as when a client floods it
//   player-mute / player-unmute <client>   the player mutes or unmutes that client by hand
//   join <client> <person>       a client with that ID joins; the person (uid-<person>) keeps their mute
//   delay-replies <ms>           how long the server takes to answer an unmute
//   revive-mutes <0|1>           unmutes TRE asks for are undone when the connection ends, as TeamSpeak does right after one
//   lag-flags <ms>               how long a mute or unmute TRE asks for takes to show up in CLIENT_IS_MUTED
//   mutes                        prints who TeamSpeak shows as muted and whose voice the server holds back
//   rejoin-client <old> <new>    that client leaves and comes back with another ID; its mute stays, as in TeamSpeak
//   transmit / receive / drain   file-backed audio for test_duplex.py
//   layout <channels>            speakers for receive / drain: 2, 6 (5.1) or 8 (7.1) channels
//   talk <0|1>                   TeamSpeak reports that we stopped or started talking
//   vad <0|1>                    TeamSpeak is on push-to-talk (0, the start) or voice activation (1)
// With --duplex or --second after the channel metadata, report outgoing plugin
// commands as "relay ...". --second also swaps the local and peer IDs.
// Each command answers "done <command>" on stdout.
//
// ts_host.exe <plugin.dll> <seconds> <config dir> --events
// loads the plugin but leaves the rest to commands on stdin (for test_connect.py), like a user clicking in TeamSpeak:
//   init / shutdown              the plugin is switched on / off in Tools > Options > Addons
//   current <tab>                the player selects that server tab (0 = none); a plugin switched on asks for it
//   use <tab>                    Plugins > TRE > Use TRE on this server tab
//   connect <tab> / disconnect <tab>   that server tab connects to / disconnects from its TeamSpeak server
//   quit
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "teamspeak/public_definitions.h"
#include "teamspeak/clientlib_publicdefinitions.h"
#include "teamspeak/public_errors.h"
#include "plugin_definitions.h"
#include "ts3_functions.h"

static char g_configDir[MAX_PATH];

static unsigned int stubError() { return 1; } // ERROR_undefined, nothing written to outputs
static uint64 stubNoConnection() { return 0; }
static void stubPath(char *path, size_t maxLen) { strncpy_s(path, maxLen, g_configDir, _TRUNCATE); }
static void stubPluginPath(char *path, size_t maxLen, const char *) { strncpy_s(path, maxLen, g_configDir, _TRUNCATE); }

// ------------------------------------------------------------------ fake channel (--channel)
static int g_codec = 0;
static int g_quality = 0;
static std::string g_listenerMeta;
static bool g_listenerHasMeta = false;
static anyID g_ownId = 1;
static anyID g_listenerId = 2;
constexpr uint64 kChannel = 7;

static char *copyString(const std::string &text) {
    char *copy = static_cast<char *>(malloc(text.size() + 1));
    memcpy(copy, text.c_str(), text.size() + 1);
    return copy;
}
static unsigned int fakeFreeMemory(void *pointer) { free(pointer); return 0; }
static void relayCommand(uint64, const char *, const char *command, int, const anyID *, const char *) {
    printf("relay %s\n", command);
    fflush(stdout);
}
static unsigned int fakeGetClientID(uint64 tab, anyID *result) { *result = tab == 2 ? 42 : g_ownId; return 0; }

// Scriptable local TeamSpeak state for test_session.py.
static std::atomic<uint64> selectedTab{0};
static std::atomic<int> inputMute{MUTEINPUT_NONE};
static std::atomic<bool> serverLost{false};
static uint64 fakeCurrentTab() { return selectedTab.load(); }
static unsigned int fakeSelfInt(uint64, size_t, int *result) {
    if (serverLost) return ERROR_not_connected;
    *result = inputMute.load();
    return 0;
}
static unsigned int fakeSetInt(uint64 tab, size_t flag, int value) {
    if (serverLost) return ERROR_not_connected;
    if (flag == CLIENT_INPUT_MUTED) {
        inputMute = value;
        printf("input %llu %d\n", tab, value);
    } else if (flag == CLIENT_INPUT_DEACTIVATED) {
        printf("ptt %llu %s\n", tab, value == INPUT_ACTIVE ? "open" : "close");
    }
    fflush(stdout);
    return 0;
}
static unsigned int fakeFlush(uint64, const char *) { return 0; }
// Mutes belong to the unique ID and outlive a reconnect. Client 3 was muted by hand before joining.
// As measured with TeamSpeak 3.6.2 and server 3.13.7: the client shows a mute or unmute as done without waiting for the
// server, though sometimes a moment after it was asked for (lag-flags).
// When the server refuses an unmute (flooding), it goes on holding the voice back. An unmute of a client that is shown as
// unmuted is ignored without an answer. A new connection of either side brings the server in line with what is shown.
static std::mutex g_muteLock;
static std::map<anyID, std::string> g_uniqueIds;
static std::set<std::string> g_mutes{"uid-3"};    // shown as muted
static std::set<std::string> g_heldBack{"uid-3"}; // not sent to us by the server
static std::atomic<int> g_replyDelay{30};
static std::atomic<int> g_flagLag{0};
static std::atomic<bool> g_reviveMutes{false};
static std::set<std::string> g_revived;
struct OldFlag { bool muted; ULONGLONG until; };
static std::map<std::string, OldFlag> g_oldFlags; // what CLIENT_IS_MUTED still says
static std::atomic<bool> g_refuseUnmutes{false};
static std::set<anyID> g_gone; // clients that left
static std::string uniqueIdOf(const anyID id) { // with g_muteLock held
    const auto it = g_uniqueIds.find(id);
    return it != g_uniqueIds.end() ? it->second : "uid-" + std::to_string(id);
}
typedef int (*serverError_t)(uint64, const char *, unsigned int, const char *, const char *);
static serverError_t g_serverError = nullptr;
static void keepOldFlag(const std::string &uniqueId) { // with g_muteLock held, before g_mutes changes
    const ULONGLONG now = GetTickCount64();
    const auto old = g_oldFlags.find(uniqueId);
    const bool muted = old != g_oldFlags.end() && now < old->second.until ? old->second.muted : g_mutes.count(uniqueId) != 0;
    g_oldFlags[uniqueId] = {muted, now + static_cast<ULONGLONG>(g_flagLag.load())};
}
static void fakeCreateReturnCode(const char *, char *code, size_t maxLen) {
    static std::atomic<int> next{0};
    snprintf(code, maxLen, "tre-%d", ++next);
}
static void answer(const uint64 tab, const char *returnCode, const unsigned int error) {
    if (returnCode == nullptr || g_serverError == nullptr) return;
    std::thread([tab, code = std::string(returnCode), error]() {
        Sleep(static_cast<DWORD>((std::max)(g_replyDelay.load(), g_flagLag.load()))); // the flag is right by then
        if (!serverLost) g_serverError(tab, "", error, code.c_str(), "");
    }).detach();
}
static unsigned int fakeMute(uint64 tab, const anyID *ids, const char *) {
    if (serverLost) return ERROR_not_connected;
    {
        std::lock_guard<std::mutex> lock(g_muteLock);
        for (; *ids; ++ids) {
            keepOldFlag(uniqueIdOf(*ids));
            g_mutes.insert(uniqueIdOf(*ids));
            g_heldBack.insert(uniqueIdOf(*ids));
            printf("mute %llu %u\n", tab, static_cast<unsigned>(*ids));
        }
        fflush(stdout);
    }
    return 0;
}
static unsigned int fakeUnmute(uint64 tab, const anyID *ids, const char *returnCode) {
    if (serverLost) return ERROR_not_connected;
    const bool refuse = g_refuseUnmutes;
    bool sent = false;
    {
        std::lock_guard<std::mutex> lock(g_muteLock);
        for (; *ids; ++ids) {
            keepOldFlag(uniqueIdOf(*ids));
            const bool shown = g_mutes.erase(uniqueIdOf(*ids)) != 0;
            if (shown && !refuse) g_heldBack.erase(uniqueIdOf(*ids));
            if (shown && g_reviveMutes) g_revived.insert(uniqueIdOf(*ids));
            sent = sent || shown;
            printf("%s %llu %u\n", !shown ? "ignored" : refuse ? "refused" : "unmute", tab, static_cast<unsigned>(*ids));
        }
        fflush(stdout);
    }
    if (sent) answer(tab, returnCode, refuse ? ERROR_client_is_flooding : ERROR_ok);
    return 0;
}
static unsigned int fakeGetClientList(uint64, anyID **result) {
    if (serverLost) return ERROR_not_connected;
    std::lock_guard<std::mutex> lock(g_muteLock);
    std::set<anyID> online{g_ownId, g_listenerId, 3};
    for (const auto &client : g_uniqueIds) online.insert(client.first);
    for (const anyID id : g_gone) online.erase(id);
    anyID *list = static_cast<anyID *>(calloc(online.size() + 1, sizeof(anyID)));
    size_t count = 0;
    for (const anyID id : online) list[count++] = id;
    *result = list;
    return 0;
}
static unsigned int fakeGetChannelOfClient(uint64, anyID, uint64 *result) { *result = kChannel; return 0; }
static unsigned int fakeGetChannelVariableAsInt(uint64, uint64 channel, size_t flag, int *result) {
    if (channel != kChannel) {
        return 1;
    }
    if (flag == CHANNEL_CODEC) {
        *result = g_codec;
        return 0;
    }
    if (flag == CHANNEL_CODEC_QUALITY) {
        *result = g_quality;
        return 0;
    }
    return 1;
}
static unsigned int fakeGetChannelClientList(uint64, uint64 channel, anyID **result) {
    if (channel != kChannel) {
        return 1;
    }
    anyID *list = static_cast<anyID *>(malloc(3 * sizeof(anyID)));
    list[0] = g_ownId;
    list[1] = g_listenerId;
    list[2] = 0;
    *result = list;
    return 0;
}
static unsigned int fakeGetClientVariableAsString(uint64, anyID client, size_t flag, char **result) {
    if (flag == CLIENT_UNIQUE_IDENTIFIER) {
        std::lock_guard<std::mutex> lock(g_muteLock);
        *result = copyString(uniqueIdOf(client));
        return 0;
    }
    if (flag != CLIENT_META_DATA) {
        return 1;
    }
    if (client == g_listenerId) {
        *result = copyString(g_listenerHasMeta ? g_listenerMeta : std::string());
        return 0;
    }
    *result = copyString(std::string());
    return 0;
}
// Volume modifier of a client (playback hook): 0 dB
static unsigned int fakeGetClientVariableAsInt(uint64, anyID id, size_t flag, int *result) {
    std::lock_guard<std::mutex> lock(g_muteLock);
    const std::string unique_id = uniqueIdOf(id);
    const auto old = g_oldFlags.find(unique_id);
    const bool muted = old != g_oldFlags.end() && GetTickCount64() < old->second.until ? old->second.muted : g_mutes.count(unique_id) != 0;
    *result = flag == CLIENT_IS_MUTED && muted;
    return 0;
}

// Channels for test_channel_move.py. Names in UTF-8, as TeamSpeak returns them.
static uint64 g_channels[] = {kChannel, 20, 21, 22, 23, 24, 25, 0};
static const char *channelName(const uint64 channel) {
    switch (channel) {
        case kChannel: return "Lobby";
        case 20: return "Ops";
        case 21: return "Hadm\xC5\xB1" "velet";
        case 22: return "\xD0\x9E\xD0\xBF\xD0\xB5\xD1\x80\xD0\xB0\xD1\x86\xD0\xB8\xD1\x8F";
        case 23: return "Alpha, Bravo";
        case 24: return "Radio \xF0\x9F\x93\xBB";
        case 25: return "ACRE Night Ops, EU";
        default: return nullptr;
    }
}
static int g_outChannels = 2; // speaker layout of the received audio: 2, 6 (5.1) or 8 (7.1) channels
static bool g_voiceActivation = false;
static unsigned int fakeGetPreProcessorConfigValue(uint64, const char *ident, char **result) {
    if (strcmp(ident, "vad") != 0) return 1;
    *result = copyString(g_voiceActivation ? "true" : "false");
    return 0;
}
static unsigned int fakeGetChannelList(uint64, uint64 **result) { *result = g_channels; return 0; }
static unsigned int fakeGetChannelVariableAsString(uint64, uint64 channel, size_t flag, char **result) {
    const char *const name = channelName(channel);
    if (flag != CHANNEL_NAME || name == nullptr) {
        return 1;
    }
    *result = copyString(name);
    return 0;
}
static unsigned int fakeRequestClientMove(uint64 tab, anyID, uint64 channel, const char *password, const char *) {
    // The password in hex: it may contain spaces and any letter
    printf("join %llu %llu x", tab, channel);
    for (const char *c = password; *c != '\0'; ++c) printf("%02x", static_cast<unsigned>(static_cast<unsigned char>(*c)));
    printf("\n");
    fflush(stdout);
    return 0;
}

typedef void (*setFunctionPointers_t)(const struct TS3Functions);
typedef void (*registerPluginID_t)(const char *);
typedef int (*init_t)();
typedef void (*shutdown_t)();
typedef void (*connectStatus_t)(uint64, int, unsigned int);
typedef void (*move_t)(uint64, anyID, uint64, uint64, int, const char *);
typedef void (*kick_t)(uint64, anyID, uint64, uint64, int, anyID, const char *, const char *, const char *);
typedef void (*ban_t)(uint64, anyID, uint64, uint64, int, anyID, const char *, const char *, uint64, const char *);
typedef void (*currentTab_t)(uint64);
typedef void (*initMenus_t)(PluginMenuItem ***, char **);
typedef void (*menuItem_t)(uint64, PluginMenuType, int, uint64);
typedef void (*talkStatus_t)(uint64, int, int, anyID);
typedef void (*captured_t)(uint64, short *, int, int, int *);
typedef void (*playback_t)(uint64, anyID, short *, int, int);
typedef void (*mixed_t)(uint64, short *, int, int, const unsigned int *, unsigned int *);
typedef void (*command_t)(uint64, const char *, const char *);
typedef void (*commandV23_t)(uint64, const char *, const char *, anyID, const char *, const char *);

// Sleeps until the next 10 ms tick of a real-time loop that started at start (milliseconds)
static void waitTick(const ULONGLONG start, const int block) {
    const ULONGLONG due = start + static_cast<ULONGLONG>(block + 1) * 10ULL;
    const ULONGLONG now = GetTickCount64();
    if (due > now) {
        Sleep(static_cast<DWORD>(due - now));
    }
}

static void runCommands(HMODULE plugin, const int seconds) {
    auto captured = (captured_t) GetProcAddress(plugin, "ts3plugin_onEditCapturedVoiceDataEvent");
    auto playback = (playback_t) GetProcAddress(plugin, "ts3plugin_onEditPlaybackVoiceDataEvent");
    auto mixed = (mixed_t) GetProcAddress(plugin, "ts3plugin_onEditMixedPlaybackVoiceDataEvent");
    auto command = (command_t) GetProcAddress(plugin, "ts3plugin_onPluginCommandEvent");
    auto commandV23 = (commandV23_t) GetProcAddress(plugin, "ts3plugin_onPluginCommandEvent_v23");
    const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(seconds) * 1000ULL;
    char line[4096];
    while (GetTickCount64() < end && fgets(line, sizeof(line), stdin) != nullptr) {
        std::string text(line);
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
            text.pop_back();
        }
        if (text == "quit") {
            break;
        }
        char path[MAX_PATH] = {};
        int number = 0;
        int channel = 0;
        // Fixed filenames in each host's private working directory. Mono microphone,
        // mono transport and stereo listener output, all signed 16-bit PCM at 48 kHz.
        if (text == "second-tab") {
            selectedTab = 2;
            auto connect = (connectStatus_t) GetProcAddress(plugin, "ts3plugin_onConnectStatusChangeEvent");
            connect(2, STATUS_CONNECTION_ESTABLISHED, 0);
        } else if (text == "lose-server" || text == "rejoin-server") {
            // The input mute stays as it was, as if TeamSpeak kept it across the reconnect
            serverLost = text == "lose-server";
            {
                std::lock_guard<std::mutex> lock(g_muteLock);
                g_mutes.insert(g_revived.begin(), g_revived.end());
                g_revived.clear();
                g_heldBack = g_mutes;
            }
            auto connect = (connectStatus_t) GetProcAddress(plugin, "ts3plugin_onConnectStatusChangeEvent");
            connect(1, serverLost ? STATUS_DISCONNECTED : STATUS_CONNECTION_ESTABLISHED, 0);
        } else if (sscanf_s(text.c_str(), "refuse-unmutes %d", &number) == 1) {
            g_refuseUnmutes = number != 0;
        } else if (sscanf_s(text.c_str(), "player-mute %d", &number) == 1) {
            std::lock_guard<std::mutex> lock(g_muteLock);
            g_oldFlags.erase(uniqueIdOf(static_cast<anyID>(number)));
            g_mutes.insert(uniqueIdOf(static_cast<anyID>(number)));
            g_heldBack.insert(uniqueIdOf(static_cast<anyID>(number)));
        } else if (sscanf_s(text.c_str(), "player-unmute %d", &number) == 1) {
            std::lock_guard<std::mutex> lock(g_muteLock);
            g_oldFlags.erase(uniqueIdOf(static_cast<anyID>(number)));
            if (g_mutes.erase(uniqueIdOf(static_cast<anyID>(number))) != 0) g_heldBack.erase(uniqueIdOf(static_cast<anyID>(number)));
        } else if (sscanf_s(text.c_str(), "delay-replies %d", &number) == 1) {
            g_replyDelay = number;
        } else if (sscanf_s(text.c_str(), "revive-mutes %d", &number) == 1) {
            g_reviveMutes = number != 0;
        } else if (sscanf_s(text.c_str(), "lag-flags %d", &number) == 1) {
            g_flagLag = number;
        } else if (text == "mutes") {
            std::lock_guard<std::mutex> lock(g_muteLock);
            printf("shown");
            for (const std::string &unique_id : g_mutes) printf(" %s", unique_id.c_str());
            printf(" | held");
            for (const std::string &unique_id : g_heldBack) printf(" %s", unique_id.c_str());
            printf("\n");
        } else if (sscanf_s(text.c_str(), "join %d %d", &number, &channel) == 2) {
            {
                std::lock_guard<std::mutex> lock(g_muteLock);
                const std::string unique_id = "uid-" + std::to_string(channel);
                g_uniqueIds[static_cast<anyID>(number)] = unique_id;
                g_gone.erase(static_cast<anyID>(number));
                if (g_mutes.count(unique_id) == 0) g_heldBack.erase(unique_id);
            }
            auto moved = (move_t) GetProcAddress(plugin, "ts3plugin_onClientMoveEvent");
            moved(1, static_cast<anyID>(number), 0, kChannel, ENTER_VISIBILITY, "");
        } else if (sscanf_s(text.c_str(), "rejoin-client %d %d", &number, &channel) == 2) {
            {
                std::lock_guard<std::mutex> lock(g_muteLock);
                g_uniqueIds[static_cast<anyID>(channel)] = uniqueIdOf(static_cast<anyID>(number));
                g_gone.insert(static_cast<anyID>(number));
                g_gone.erase(static_cast<anyID>(channel));
                if (g_mutes.count(uniqueIdOf(static_cast<anyID>(channel))) == 0) g_heldBack.erase(uniqueIdOf(static_cast<anyID>(channel)));
            }
            auto moved = (move_t) GetProcAddress(plugin, "ts3plugin_onClientMoveEvent");
            moved(1, static_cast<anyID>(number), kChannel, 0, LEAVE_VISIBILITY, "");
            moved(1, static_cast<anyID>(channel), 0, kChannel, ENTER_VISIBILITY, "");
        } else if (sscanf_s(text.c_str(), "layout %d", &number) == 1) {
            g_outChannels = number == 6 || number == 8 ? number : 2;
        } else if (sscanf_s(text.c_str(), "vad %d", &number) == 1) {
            g_voiceActivation = number != 0;
        } else if (sscanf_s(text.c_str(), "talk %d", &number) == 1) {
            auto talk = (talkStatus_t) GetProcAddress(plugin, "ts3plugin_onTalkStatusChangeEvent");
            talk(1, number ? STATUS_TALKING : STATUS_NOT_TALKING, 0, g_ownId);
        } else if (text == "manual-mute") {
            inputMute = MUTEINPUT_MUTED;
        } else if (text == "manual-unmute") {
            inputMute = MUTEINPUT_NONE;
        } else if ((text == "transmit" || text == "receive" || text == "drain") && captured && playback && mixed) {
            const bool tx = text == "transmit";
            const bool drain = text == "drain";
            FILE *in = nullptr, *out = nullptr;
            if (!drain) fopen_s(&in, tx ? "mic.raw" : "wire.raw", "rb");
            fopen_s(&out, tx ? "wire.raw" : "speaker.raw", "wb");
            int b = 0;
            short block[480];
            const ULONGLONG start = GetTickCount64();
            while (out && (drain ? b < 25 : in && fread(block, sizeof(short), 480, in) == 480)) {
                if (tx) {
                    int edited = 2;
                    captured(1, block, 480, 1, &edited);
                    if (!(edited & 2)) memset(block, 0, sizeof(block));
                    if (fwrite(block, sizeof(short), 480, out) != 480) break;
                } else {
                    if (!drain) playback(1, g_listenerId, block, 480, 1);
                    short speaker[480 * 8] = {};
                    const unsigned int speakers[] = {1, 2, 4, 8, 0x10, 0x20, 0x200, 0x400};
                    unsigned int mask = (1u << g_outChannels) - 1;
                    mixed(1, speaker, 480, g_outChannels, speakers, &mask);
                    const size_t count = static_cast<size_t>(480) * g_outChannels;
                    if (fwrite(speaker, sizeof(short), count, out) != count) break;
                }
                waitTick(start, b++);
            }
            if (in) fclose(in);
            if (out) fclose(out);
            if (!b) {
                printf("error %s\n", text.c_str());
                fflush(stdout);
                continue;
            }
        } else if (sscanf_s(text.c_str(), "capture %d %259s", &number, path, static_cast<unsigned>(sizeof(path))) == 2 && captured != nullptr) {
            FILE *out = nullptr;
            fopen_s(&out, path, "wb");
            short block[480];
            int sample = 0;
            const ULONGLONG start = GetTickCount64();
            for (int b = 0; b < number / 10; ++b) {
                for (short &x : block) {
                    x = static_cast<short>(3000.0 * std::sin(2.0 * 3.14159265358979 * 300.0 * sample++ / 48000.0));
                }
                int edited = 2; // TeamSpeak: bit 2 set = this audio will be sent
                captured(1, block, 480, 1, &edited);
                if (out != nullptr) {
                    fwrite(block, sizeof(short), 480, out);
                }
                waitTick(start, b);
            }
            if (out != nullptr) {
                fclose(out);
            }
        } else if (sscanf_s(text.c_str(), "playback %d %259s", &number, path, static_cast<unsigned>(sizeof(path))) == 2 && playback != nullptr) {
            FILE *in = nullptr;
            fopen_s(&in, path, "rb");
            if (in != nullptr) {
                short block[480];
                const ULONGLONG start = GetTickCount64();
                int b = 0;
                while (fread(block, sizeof(short), 480, in) == 480) {
                    playback(1, static_cast<anyID>(number), block, 480, 1);
                    waitTick(start, b++);
                }
                fclose(in);
            }
        } else if (sscanf_s(text.c_str(), "leave %d", &number) == 1 || sscanf_s(text.c_str(), "timeout %d", &number) == 1) {
            auto moved = (move_t) GetProcAddress(plugin, text[0] == 'l' ? "ts3plugin_onClientMoveEvent" : "ts3plugin_onClientMoveTimeoutEvent");
            {
                std::lock_guard<std::mutex> lock(g_muteLock);
                g_gone.insert(static_cast<anyID>(number));
            }
            moved(1, static_cast<anyID>(number), kChannel, 0, LEAVE_VISIBILITY, "");
        } else if (sscanf_s(text.c_str(), "kick %d", &number) == 1) {
            auto kicked = (kick_t) GetProcAddress(plugin, "ts3plugin_onClientKickFromServerEvent");
            if (kicked != nullptr) kicked(1, static_cast<anyID>(number), kChannel, 0, LEAVE_VISIBILITY, 9, "admin", "uid", "");
        } else if (sscanf_s(text.c_str(), "ban %d", &number) == 1) {
            auto banned = (ban_t) GetProcAddress(plugin, "ts3plugin_onClientBanFromServerEvent");
            if (banned != nullptr) banned(1, static_cast<anyID>(number), kChannel, 0, LEAVE_VISIBILITY, 9, "admin", "uid", 0, "");
        } else if (sscanf_s(text.c_str(), "move %d %d", &number, &channel) == 2) {
            auto moved = (move_t) GetProcAddress(plugin, "ts3plugin_onClientMoveEvent");
            moved(1, static_cast<anyID>(number), kChannel, static_cast<uint64>(channel), RETAIN_VISIBILITY, "");
        } else if (text.compare(0, 8, "command ") == 0 || text.compare(0, 13, "command-from ") == 0) {
            // TeamSpeak names the sender's plugin after its DLL
            std::string name = "tre_win64";
            std::string body = text.substr(text.find(' ') + 1);
            if (text[7] == '-') {
                const size_t space = body.find(' ');
                name = body.substr(0, space);
                body = space == std::string::npos ? std::string() : body.substr(space + 1);
            }
            if (commandV23 != nullptr) {
                commandV23(1, name.c_str(), body.c_str(), g_listenerId, "listener", "uid");
            } else if (command != nullptr) {
                command(1, name.c_str(), body.c_str());
            }
        } else {
            printf("unknown %s\n", text.c_str());
            fflush(stdout);
            continue;
        }
        printf("done %s\n", text.c_str());
        fflush(stdout);
    }
}

// ------------------------------------------------------------------ server events (--events)
static uint64 g_currentTab = 0;
static uint64 g_connectedTabs = 0; // bit n = tab n is on its server
static uint64 eventsCurrentTab() { return g_currentTab; }
static unsigned int eventsConnectionStatus(uint64 tab, int *result) {
    *result = (tab < 64 && (g_connectedTabs >> tab) & 1) ? STATUS_CONNECTION_ESTABLISHED : STATUS_DISCONNECTED;
    return 0;
}

static int runEvents(HMODULE plugin, const int seconds) {
    auto init = (init_t) GetProcAddress(plugin, "ts3plugin_init");
    auto shutdown = (shutdown_t) GetProcAddress(plugin, "ts3plugin_shutdown");
    auto connectStatus = (connectStatus_t) GetProcAddress(plugin, "ts3plugin_onConnectStatusChangeEvent");
    auto currentTab = (currentTab_t) GetProcAddress(plugin, "ts3plugin_currentServerConnectionChanged");
    auto initMenus = (initMenus_t) GetProcAddress(plugin, "ts3plugin_initMenus");
    auto menuEvent = (menuItem_t) GetProcAddress(plugin, "ts3plugin_onMenuItemEvent");
    if (!init || !shutdown || !connectStatus || !currentTab || !initMenus || !menuEvent) {
        printf("missing exports\n");
        return 1;
    }
    bool running = false;
    const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(seconds) * 1000ULL;
    char line[256];
    while (GetTickCount64() < end && fgets(line, sizeof(line), stdin) != nullptr) {
        std::string text(line);
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
            text.pop_back();
        }
        if (text == "quit") {
            break;
        }
        unsigned long long tab = 0;
        const ULONGLONG t0 = GetTickCount64();
        if (text == "init") {
            printf("init: %d\n", init());
            running = true;
        } else if (text == "shutdown") {
            shutdown();
            running = false;
        } else if (sscanf_s(text.c_str(), "current %llu", &tab) == 1) {
            g_currentTab = tab;
            if (running) currentTab(tab);
        } else if (sscanf_s(text.c_str(), "use %llu", &tab) == 1) {
            PluginMenuItem **items = nullptr;
            char *icon = nullptr;
            initMenus(&items, &icon);
            for (PluginMenuItem **item = items; item != nullptr && *item != nullptr; ++item) {
                if (strcmp((*item)->text, "Use TRE on this server tab") == 0) {
                    menuEvent(tab, (*item)->type, (*item)->id, 0);
                }
            }
        } else if (sscanf_s(text.c_str(), "connect %llu", &tab) == 1) {
            g_connectedTabs |= 1ULL << (tab & 63);
            if (running) connectStatus(tab, STATUS_CONNECTION_ESTABLISHED, 0); // a disabled plugin gets no events
        } else if (sscanf_s(text.c_str(), "disconnect %llu", &tab) == 1) {
            g_connectedTabs &= ~(1ULL << (tab & 63));
            if (running) connectStatus(tab, STATUS_DISCONNECTED, 0);
        } else {
            printf("unknown %s\n", text.c_str());
            fflush(stdout);
            continue;
        }
        printf("done %s (%llu ms)\n", text.c_str(), GetTickCount64() - t0);
        fflush(stdout);
    }
    if (running) {
        shutdown();
    }
    printf("exit\n");
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        return 2;
    }
    strncpy_s(g_configDir, argv[3], _TRUNCATE);
    const bool channel = argc >= 8 && strcmp(argv[4], "--channel") == 0;
    const bool events = argc >= 5 && strcmp(argv[4], "--events") == 0;

    TS3Functions funcs;
    void **slots = reinterpret_cast<void **>(&funcs);
    for (size_t i = 0; i < sizeof(funcs) / sizeof(void *); ++i) {
        slots[i] = reinterpret_cast<void *>(&stubError);
    }
    funcs.getCurrentServerConnectionHandlerID = &stubNoConnection;
    funcs.getClientID = &fakeGetClientID;
    funcs.getAppPath = &stubPath;
    funcs.getResourcesPath = &stubPath;
    funcs.getConfigPath = &stubPath;
    funcs.getPluginPath = &stubPluginPath;
    if (events) {
        funcs.getCurrentServerConnectionHandlerID = &eventsCurrentTab;
        funcs.getConnectionStatus = &eventsConnectionStatus;
    }
    if (channel) {
        funcs.getChannelVariableAsString = &fakeGetChannelVariableAsString;
        if (argc >= 9 && (strcmp(argv[8], "--second") == 0 || strcmp(argv[8], "--duplex") == 0)) {
            funcs.sendPluginCommand = &relayCommand;
            funcs.getCurrentServerConnectionHandlerID = &fakeCurrentTab;
            funcs.getClientSelfVariableAsInt = &fakeSelfInt;
            funcs.setClientSelfVariableAsInt = &fakeSetInt;
            funcs.flushClientSelfUpdates = &fakeFlush;
            funcs.requestMuteClients = &fakeMute;
            funcs.requestUnmuteClients = &fakeUnmute;
            funcs.getClientList = &fakeGetClientList;
            funcs.createReturnCode = &fakeCreateReturnCode;
            funcs.getChannelList = &fakeGetChannelList;
            funcs.requestClientMove = &fakeRequestClientMove;
            funcs.getPreProcessorConfigValue = &fakeGetPreProcessorConfigValue;
        }
        if (argc >= 9 && strcmp(argv[8], "--second") == 0) {
            g_ownId = 2;
            g_listenerId = 1;
        }
        g_codec = atoi(argv[5]);
        g_quality = atoi(argv[6]);
        g_listenerHasMeta = strcmp(argv[7], "-") != 0;
        if (g_listenerHasMeta) {
            // "\n" in the argument stands for a line break
            const std::string raw = argv[7];
            for (size_t i = 0; i < raw.size(); ++i) {
                if (raw[i] == '\\' && i + 1 < raw.size() && raw[i + 1] == 'n') {
                    g_listenerMeta += '\n';
                    ++i;
                } else {
                    g_listenerMeta += raw[i];
                }
            }
        }
        funcs.freeMemory = &fakeFreeMemory;
        funcs.getChannelOfClient = &fakeGetChannelOfClient;
        funcs.getChannelVariableAsInt = &fakeGetChannelVariableAsInt;
        funcs.getChannelClientList = &fakeGetChannelClientList;
        funcs.getClientVariableAsString = &fakeGetClientVariableAsString;
        funcs.getClientVariableAsInt = &fakeGetClientVariableAsInt;
    }

    HMODULE plugin = LoadLibraryA(argv[1]);
    if (!plugin) {
        printf("LoadLibrary failed %lu\n", GetLastError());
        return 1;
    }
    auto setFunctionPointers = (setFunctionPointers_t) GetProcAddress(plugin, "ts3plugin_setFunctionPointers");
    auto registerPluginID = (registerPluginID_t) GetProcAddress(plugin, "ts3plugin_registerPluginID");
    auto init = (init_t) GetProcAddress(plugin, "ts3plugin_init");
    auto shutdown = (shutdown_t) GetProcAddress(plugin, "ts3plugin_shutdown");
    if (!setFunctionPointers || !init || !shutdown) {
        printf("missing exports\n");
        return 1;
    }
    setFunctionPointers(funcs);
    g_serverError = (serverError_t) GetProcAddress(plugin, "ts3plugin_onServerErrorEvent");
    if (registerPluginID) {
        registerPluginID("acre2_test");
    }
    if (events) {
        printf("loaded\n");
        fflush(stdout);
        return runEvents(plugin, atoi(argv[2]));
    }
    printf("init: %d\n", init());
    // Simulate "connected to a TeamSpeak server": this is what starts the plugin's pipe server
    auto connectStatus = (connectStatus_t) GetProcAddress(plugin, "ts3plugin_onConnectStatusChangeEvent");
    selectedTab = 1;
    connectStatus(1, STATUS_CONNECTION_ESTABLISHED, 0);
    printf("connected\n");
    fflush(stdout);

    if (channel) {
        runCommands(plugin, atoi(argv[2]));
    } else {
        Sleep(static_cast<DWORD>(atoi(argv[2]) * 1000));
    }

    ULONGLONG t0 = GetTickCount64();
    connectStatus(1, STATUS_DISCONNECTED, 0);
    printf("disconnect took %llu ms\n", GetTickCount64() - t0);
    t0 = GetTickCount64();
    shutdown();
    printf("shutdown took %llu ms\n", GetTickCount64() - t0);
    fflush(stdout);
    return 0;
}
