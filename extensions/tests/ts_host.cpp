// Minimal stand-in for the TeamSpeak client: loads an ACRE2 TS plugin DLL with stub TS functions,
// so the plugin's pipe server can be tested without TeamSpeak. Not connected to any TS server.
// Usage: ts_host.exe <plugin.dll> <seconds> <config dir>
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>

#include "teamspeak/public_definitions.h"
#include "plugin_definitions.h"
#include "ts3_functions.h"

static char g_configDir[MAX_PATH];

static unsigned int stubError() { return 1; } // ERROR_undefined, nothing written to outputs
static uint64 stubNoConnection() { return 0; }
static void stubPath(char *path, size_t maxLen) { strncpy_s(path, maxLen, g_configDir, _TRUNCATE); }
static void stubPluginPath(char *path, size_t maxLen, const char *) { strncpy_s(path, maxLen, g_configDir, _TRUNCATE); }

typedef void (*setFunctionPointers_t)(const struct TS3Functions);
typedef void (*registerPluginID_t)(const char *);
typedef int (*init_t)();
typedef void (*shutdown_t)();
typedef void (*connectStatus_t)(uint64, int, unsigned int);

int main(int argc, char **argv) {
    if (argc < 4) {
        return 2;
    }
    strncpy_s(g_configDir, argv[3], _TRUNCATE);

    TS3Functions funcs;
    void **slots = reinterpret_cast<void **>(&funcs);
    for (size_t i = 0; i < sizeof(funcs) / sizeof(void *); ++i) {
        slots[i] = reinterpret_cast<void *>(&stubError);
    }
    funcs.getCurrentServerConnectionHandlerID = &stubNoConnection;
    funcs.getAppPath = &stubPath;
    funcs.getResourcesPath = &stubPath;
    funcs.getConfigPath = &stubPath;
    funcs.getPluginPath = &stubPluginPath;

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
    if (registerPluginID) {
        registerPluginID("acre2_test");
    }
    printf("init: %d\n", init());
    // Simulate "connected to a TeamSpeak server": this is what starts the plugin's pipe server
    auto connectStatus = (connectStatus_t) GetProcAddress(plugin, "ts3plugin_onConnectStatusChangeEvent");
    connectStatus(1, STATUS_CONNECTION_ESTABLISHED, 0);
    printf("connected\n");
    fflush(stdout);

    Sleep(static_cast<DWORD>(atoi(argv[2]) * 1000));

    ULONGLONG t0 = GetTickCount64();
    connectStatus(1, STATUS_DISCONNECTED, 0);
    printf("disconnect took %llu ms\n", GetTickCount64() - t0);
    t0 = GetTickCount64();
    shutdown();
    printf("shutdown took %llu ms\n", GetTickCount64() - t0);
    fflush(stdout);
    return 0;
}
