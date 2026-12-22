#include "shared.hpp"
#include "logging.hpp"
#include "signal.hpp"
#include "controller.hpp"

BOOLEAN WINAPI DllMain(IN HINSTANCE hDllHandle,
    IN DWORD     nReason,
    IN LPVOID    Reserved) {
    BOOLEAN bSuccess = TRUE;

    switch (nReason) {
    case DLL_PROCESS_ATTACH:
        acre::logging::open_file("logs/tre_dll.log");
        LOG(INFO) << "ACRE Loaded";

        break;
    case DLL_PROCESS_DETACH:
        if (Reserved == NULL) {
            //acre::signal::controller::get().stop();
            LOG(INFO) << "ACRE unloaded and halted";
            acre::logging::close();
        }
        break;
    }

    return bSuccess;

}
