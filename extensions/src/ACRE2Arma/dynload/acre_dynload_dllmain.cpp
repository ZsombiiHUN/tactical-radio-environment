#include "shared.hpp"
#include "logging.hpp"
#include "dynloader.hpp"

BOOLEAN WINAPI DllMain(IN HINSTANCE hDllHandle,
    IN DWORD     nReason,
    IN LPVOID    Reserved) {
    BOOLEAN bSuccess = TRUE;

    switch (nReason) {
    case DLL_PROCESS_ATTACH:
        acre::logging::open_file("logs/ace_dynload.log");

        // Register functions
        acre::dynloader::get().register_functions();

        break;
    case DLL_PROCESS_DETACH:
        if (Reserved == NULL) {
            acre::logging::close();
        }
        break;
    }

    return bSuccess;

}
