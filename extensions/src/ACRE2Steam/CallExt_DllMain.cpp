#include "compat.h"
#include "Macros.h"
#include "Utf8Path.h"
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include "shlobj.h"
#include "Shlwapi.h"
#include "shellapi.h"

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")

// All paths are handled as wide strings: Windows user folders can contain characters
// (e.g. accented letters in the user name) that the narrow "A" functions cannot represent.

enum class SteamCommand : uint8_t  {
    Check,
    GetPath,
    DoCopy
};

extern "C" {
    __declspec (dllexport) void __stdcall RVExtensionVersion(char *output, int outputSize);
    __declspec(dllexport) void __stdcall RVExtension(char *output, int outputSize, const char *function);
};

void __stdcall RVExtensionVersion(char *output, int outputSize) {
    sprintf_s(output, outputSize - 1, "%s", ACRE_VERSION);
}

namespace {

constexpr const wchar_t *POPUP_TITLE_ERROR = L"TRE Installation Error";
constexpr const wchar_t *POPUP_TITLE_SUCCESS = L"TRE Installation Success";

#ifdef ACRE_PIPE_SUFFIX
std::wstring test_env(const wchar_t *name) {
    std::wstring value(32768, L'\0');
    const DWORD length = GetEnvironmentVariableW(name, &value[0], static_cast<DWORD>(value.size()));
    value.resize(length < value.size() ? length : 0);
    return value;
}

// Test build: no real pop-ups. The text is appended (UTF-8) to the file named by
// TRE_TEST_POPUP_LOG and the answer is the one that keeps Arma running.
int32_t popup(const std::wstring &text, const wchar_t *title, const UINT type) {
    const std::wstring log = test_env(L"TRE_TEST_POPUP_LOG");
    if (!log.empty()) {
        std::ofstream file(log, std::ios::app | std::ios::binary);
        file << acre::wideToUtf8(title) << "\n" << acre::wideToUtf8(text) << "\n----\n";
    }
    switch (type & MB_TYPEMASK) {
        case MB_YESNO: return IDYES;
        case MB_CANCELTRYCONTINUE: return IDCONTINUE;
        default: return IDOK;
    }
}
#else
// Topmost so the box cannot open hidden behind a fullscreen Arma window.
int32_t popup(const std::wstring &text, const wchar_t *title, const UINT type) {
    return MessageBoxW(nullptr, text.c_str(), title, type | MB_TOPMOST | MB_SETFOREGROUND);
}
#endif

void writeOutput(char *output, const int outputSize, const std::string &text) {
    if (outputSize <= 0) {
        return;
    }
    strncpy_s(output, static_cast<size_t>(outputSize), text.c_str(), _TRUNCATE);
}

std::vector<std::wstring> get_cmdline() {
    std::vector<std::wstring> cmdline;

    int32_t argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv != nullptr) {
        for (int32_t i = 0; i < argc; ++i) {
            cmdline.emplace_back(argv[i]);
        }
        LocalFree(argv);
    }

    const std::wstring par_opt(L"-par=");
    std::wstring par_path;
    for (auto const &option : cmdline) {
        if (option.rfind(par_opt, 0) == 0) {
            par_path = option.substr(par_opt.length());
            break;
        }
    }

    // Append all options from parameter file
    if (!par_path.empty()) {
        std::ifstream par_file(par_path);

        if (par_file.is_open()) {
            std::string line;

            std::getline(par_file, line);
            if (line == "class Arg") { // ignore old format
                return cmdline;
            }

            par_file.seekg(0, par_file.beg);

            while (std::getline(par_file, line)) {
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                cmdline.push_back(acre::utf8ToWide(line));
            }
        }
    }

    return cmdline;
}

bool skip_plugin_copy() {
    for (auto const &option : get_cmdline()) {
        if ((option == L"-skipTrePluginCopy") || (option == L"-skipAcrePluginCopy")) {
            return true;
        }
    }

    return false;
}

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

// Folder of this DLL, with a trailing backslash.
std::wstring find_mod_folder() {
    std::wstring module_path(32768, L'\0');
    const DWORD length = GetModuleFileNameW(reinterpret_cast<HINSTANCE>(&__ImageBase), &module_path[0], static_cast<DWORD>(module_path.size()));
    module_path.resize(length);

    const size_t slash = module_path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) {
        return std::wstring();
    }
    return module_path.substr(0, slash + 1);
}

std::wstring find_mod_file(const std::wstring &filename) {
    const std::wstring path = find_mod_folder() + filename;
    if (!PathFileExistsW(path.c_str())) {
        return std::wstring();
    }
    return path;
}

// view: KEY_WOW64_32KEY or KEY_WOW64_64KEY
std::wstring ReadRegValue(const HKEY root, const std::wstring &key, const std::wstring &name, const REGSAM view) {
    HKEY hkey;
    if (RegOpenKeyExW(root, key.c_str(), 0, KEY_READ | view, &hkey) != ERROR_SUCCESS) {
        return std::wstring();
    }

    DWORD type = 0;
    DWORD cbData = 0;
    if ((RegQueryValueExW(hkey, name.c_str(), nullptr, &type, nullptr, &cbData) != ERROR_SUCCESS) || (type != REG_SZ)) {
        RegCloseKey(hkey);
        return std::wstring();
    }

    std::wstring value(cbData / sizeof(wchar_t) + 1, L'\0');
    if (RegQueryValueExW(hkey, name.c_str(), nullptr, nullptr, reinterpret_cast<LPBYTE>(&value[0]), &cbData) != ERROR_SUCCESS) {
        RegCloseKey(hkey);
        return std::wstring();
    }

    RegCloseKey(hkey);

    const size_t firstNull = value.find_first_of(L'\0');
    if (firstNull != std::wstring::npos) {
        value.resize(firstNull);
    }

    return value;
}

bool compare_file(const std::wstring &pathA, const std::wstring &pathB) {
    // Open both files at the end to check their size
    std::ifstream fileA(pathA, std::ifstream::ate | std::ifstream::binary);
    std::ifstream fileB(pathB, std::ifstream::ate | std::ifstream::binary);

    if (!fileA.is_open() || !fileB.is_open()) {
        return false;
    }

    if (fileA.tellg() != fileB.tellg()) {
        return false;
    }

    // Files are of the same size. Rewind and compare file contents
    fileA.seekg(0);
    fileB.seekg(0);

    std::istreambuf_iterator<char> beginA(fileA);
    std::istreambuf_iterator<char> beginB(fileB);

    return std::equal(beginA, std::istreambuf_iterator<char>(), beginB);
}

bool is_directory(const std::wstring &path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return (attributes != INVALID_FILE_ATTRIBUTES) && ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

void checkTsLocations(const std::wstring &appData, const HKEY root, const REGSAM view, std::vector<std::wstring> &tsLocations, std::vector<std::wstring> &tsDeleteLocations) {
    const std::wstring rootkey = ReadRegValue(root, L"SOFTWARE\\TeamSpeak 3 Client", L"", view);
    if (rootkey.empty()) {
        return;
    }

    const std::wstring configLocation = ReadRegValue(root, L"SOFTWARE\\TeamSpeak 3 Client", L"ConfigLocation", view);
    if (configLocation == L"0") {
        tsLocations.push_back(appData);
        tsDeleteLocations.push_back(rootkey);
    } else {
        tsLocations.push_back(rootkey);
        tsDeleteLocations.push_back(rootkey + L"\\config");
    }
}

void push_unique(std::vector<std::wstring> &list, const std::wstring &value) {
    if (!value.empty() && (std::find(list.begin(), list.end(), value) == list.end())) {
        list.push_back(value);
    }
}

// Manpack (https://github.com/ZsombiiHUN/manpack) keeps its plugins here. Empty if the user has never started it.
std::wstring find_manpack_folder() {
#ifdef ACRE_PIPE_SUFFIX
    const std::wstring folder = test_env(L"TRE_TEST_MANPACK_LOCATION");
#else
    std::wstring folder;
    wchar_t *appData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appData))) {
        folder = std::wstring(appData) + L"\\Manpack";
    }
    CoTaskMemFree(appData);
#endif
    return is_directory(folder) ? folder : std::wstring();
}

// Puts the plugin into a running or closed Manpack. Windows does not let a loaded DLL be overwritten, but it can be
// renamed; Manpack notices the new file and loads it within seconds. A plugin that is new to it, it asks about.
// Returns ERROR_SUCCESS or the error.
DWORD update_manpack_plugin(const std::wstring &source, const std::wstring &manpack_folder) {
    const std::wstring plugin_folder = manpack_folder + L"\\plugins";
    const std::wstring target = plugin_folder + L"\\tre_manpack.dll";
    if (compare_file(source, target)) {
        return ERROR_SUCCESS;
    }

    CreateDirectoryW(plugin_folder.c_str(), nullptr); // Fails if it exists, which is fine.
    const std::wstring fresh = target + L".new";
    if (!CopyFileW(source.c_str(), fresh.c_str(), false)) {
        return GetLastError();
    }

    // An old file stays in use until Manpack has loaded its successor, so there may be more than one
    std::wstring old;
    for (int32_t i = 0; i < 10; ++i) {
        const std::wstring candidate = target + L".old" + std::to_wstring(i);
        if ((DeleteFileW(candidate.c_str()) || (GetLastError() == ERROR_FILE_NOT_FOUND)) && old.empty()) {
            old = candidate;
        }
    }
    const bool moved = !old.empty() && MoveFileExW(target.c_str(), old.c_str(), 0);
    if (!MoveFileExW(fresh.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        const DWORD last_error = GetLastError();
        if (moved) {
            MoveFileExW(old.c_str(), target.c_str(), 0);
        }
        DeleteFileW(fresh.c_str());
        return last_error;
    }
    if (moved) {
        DeleteFileW(old.c_str()); // Works unless Manpack is running
    }
    return ERROR_SUCCESS;
}

const std::wstring NO_TEAMSPEAK_MESSAGE =
    L"TRE was unable to find TeamSpeak 3 or Manpack. TRE needs one of them for voice. If you do have a TeamSpeak 3 installation please copy the plugins yourself or reinstall TeamSpeak 3.\n\n"
    L"Copy:\n" + std::wstring(L"%MODFOLDER%") + L"plugin\\tre_win64.dll\n"
    L"to:\n%APPDATA%\\TS3Client\\plugins\\\n\n"
    L"If you are sure you have one of them installed and wish to prevent this message from appearing again remove tre_steam.dll and tre_steam_x64.dll from your @tre folder.\n\n"
    L"Continue anyway?";

// Returns false if the user chose to close Arma.
bool show_no_teamspeak(char *output, const int outputSize) {
    std::wstring message = NO_TEAMSPEAK_MESSAGE;
    const std::wstring token = L"%MODFOLDER%";
    message.replace(message.find(token), token.length(), find_mod_folder());

    if (popup(message, POPUP_TITLE_ERROR, MB_YESNO | MB_ICONEXCLAMATION) == IDYES) {
        writeOutput(output, outputSize, "[-3,true]");
        return true;
    }
    TerminateProcess(GetCurrentProcess(), 0);
    return false;
}

void do_copy(char *output, const int outputSize, const std::string &current_version) {
    const std::wstring path_x86 = find_mod_file(L"plugin\\tre_win32.dll");
    const std::wstring path_x64 = find_mod_file(L"plugin\\tre_win64.dll");
    if (path_x86.empty() || path_x64.empty()) {
        const std::wstring message = L"TRE was unable to find TeamSpeak 3 plugin file.\n\nMissing file: " + find_mod_folder() + L"plugin\\tre_win32.dll\n\nThe TRE installation is likely corrupted. Please reinstall.";
        popup(message, POPUP_TITLE_ERROR, MB_OK | MB_ICONERROR);
        TerminateProcess(GetCurrentProcess(), 0);
        return;
    }

    // Older or hand-made packages may lack the Manpack plugin; TeamSpeak works without it.
    const std::wstring path_manpack = find_mod_file(L"plugin\\tre_manpack.dll");
    const std::wstring manpack_folder = path_manpack.empty() ? std::wstring() : find_manpack_folder();
    if (!manpack_folder.empty()) {
        const DWORD error = update_manpack_plugin(path_manpack, manpack_folder);
        if (error != ERROR_SUCCESS) {
            const std::wstring message = L"TRE was unable to copy the Manpack plugin (error " + std::to_wstring(error) + L").\n\nYou can close Manpack and copy it yourself:\n" + path_manpack + L"\nto:\n" + manpack_folder + L"\\plugins\\\n\nWould you like to run Arma 3 anyway?";
            if (popup(message, POPUP_TITLE_ERROR, MB_YESNO | MB_ICONEXCLAMATION) == IDNO) {
                TerminateProcess(GetCurrentProcess(), 0);
                return;
            }
        }
    }

    std::vector<std::wstring> ts_locations;        // Locations to copy the TS dll to.
    std::vector<std::wstring> ts_delete_locations; // Locations to remove the TS dll from.

    // Teamspeak 3.1 location - Default location - Roaming Appdata.
    std::wstring appData;
    wchar_t *appDataRoaming = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appDataRoaming))) {
        appData = std::wstring(appDataRoaming) + L"\\TS3Client";
    }
    CoTaskMemFree(appDataRoaming);

#ifdef ACRE_PIPE_SUFFIX
    // Test build: never touch the real TeamSpeak, use only the folder the test gives.
    const std::wstring testLocation = test_env(L"TRE_TEST_TS_LOCATION");
    if (!testLocation.empty()) {
        ts_locations.push_back(testLocation);
    }
#else
    checkTsLocations(appData, HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY, ts_locations, ts_delete_locations);
    checkTsLocations(appData, HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY, ts_locations, ts_delete_locations);
    checkTsLocations(appData, HKEY_CURRENT_USER, KEY_WOW64_32KEY, ts_locations, ts_delete_locations);
    checkTsLocations(appData, HKEY_CURRENT_USER, KEY_WOW64_64KEY, ts_locations, ts_delete_locations);

    // No registry entry (e.g. a portable install), but the default config folder exists.
    if (ts_locations.empty() && !appData.empty() && is_directory(appData)) {
        ts_locations.push_back(appData);
    }
#endif

    // Remove duplicates
    std::vector<std::wstring> unique_ts_locations;
    std::vector<std::wstring> unique_delete_ts_locations;
    for (auto const &location : ts_delete_locations) {
        push_unique(unique_delete_ts_locations, location);
    }
    for (auto const &location : ts_locations) {
        push_unique(unique_ts_locations, location);
    }
    // If we are going to copy to a folder do not remove the plugin from it.
    for (auto const &location : unique_ts_locations) {
        unique_delete_ts_locations.erase(std::remove(unique_delete_ts_locations.begin(), unique_delete_ts_locations.end(), location), unique_delete_ts_locations.end());
    }

    // Only folders that really exist count as an installation.
    std::vector<std::wstring> existing_ts_locations;
    for (auto const &location : unique_ts_locations) {
        if (is_directory(location)) {
            existing_ts_locations.push_back(location);
        }
    }

    // No locations to copy to.
    if (existing_ts_locations.empty()) {
        if (!manpack_folder.empty()) {
            writeOutput(output, outputSize, "[0]");
            return;
        }
        show_no_teamspeak(output, outputSize);
        return;
    }

    bool updateRequired = false;
    std::wstring found_paths;
    for (auto const &location : existing_ts_locations) {
        const std::wstring plugin_folder = location + L"\\plugins";

        // If plugins folder does not exist - create it
        CreateDirectoryW(plugin_folder.c_str(), nullptr); // This will silently fail if it exists - Exactly what we want.

        const std::wstring ts_path_x86 = plugin_folder + L"\\tre_win32.dll";
        const std::wstring ts_path_x64 = plugin_folder + L"\\tre_win64.dll";
        if (compare_file(ts_path_x86, path_x86) && compare_file(ts_path_x64, path_x64)) { // Only copy if files don't match.
            continue;
        }

        updateRequired = true;
        bool try_copy = true;
        do {
            if (!CopyFileW(path_x86.c_str(), ts_path_x86.c_str(), false) || !CopyFileW(path_x64.c_str(), ts_path_x64.c_str(), false)) {
                const DWORD last_error = GetLastError();
                if (last_error == ERROR_SHARING_VIOLATION) {
                    const int32_t result = popup(L"TRE was unable to copy the TeamSpeak 3 plugin due to it being in use. Please close any instances of TeamSpeak 3 and click \"Try Again\".\n\nIf you would like to close Arma 3, click Cancel. Press Continue to launch Arma 3 regardless.", POPUP_TITLE_ERROR, MB_CANCELTRYCONTINUE | MB_ICONEXCLAMATION);
                    if (result == IDCANCEL) {
                        TerminateProcess(GetCurrentProcess(), 0);
                        return;
                    } else if (result == IDCONTINUE) {
                        writeOutput(output, outputSize, "[-4,true," + std::to_string(last_error) + "]");
                        return;
                    }
                } else {
                    const std::wstring message = L"TRE was unable to copy the TeamSpeak 3 plugin (error " + std::to_wstring(last_error) + L").\n\nYou can copy it yourself:\n" + path_x64 + L"\nto:\n" + plugin_folder + L"\\\n\nOr restart Steam as administrator (right click on the shortcut -> run as administrator) and relaunch Arma 3 with TRE loaded. You only need to do this when TRE is updated.\n\nWould you like to run Arma 3 anyway?";
                    if (popup(message, POPUP_TITLE_ERROR, MB_YESNO | MB_ICONEXCLAMATION) == IDNO) {
                        TerminateProcess(GetCurrentProcess(), 0);
                        return;
                    }
                    writeOutput(output, outputSize, "[-5,true," + std::to_string(last_error) + "]");
                    return;
                }
            } else {
                found_paths += location + L"\n";
                try_copy = false;
            }
        } while (try_copy);
    }

    std::wstring remove_paths;
    for (auto const &location : unique_delete_ts_locations) {
        const std::wstring plugin_folder = location + L"\\plugins";

        // Skip directory if the plugins folder does not exist.
        if (!is_directory(plugin_folder)) {
            continue;
        }

        const std::vector<std::wstring> files = { plugin_folder + L"\\tre_win64.dll", plugin_folder + L"\\tre_win32.dll" };

        bool popupLocationNotify = false;
        for (auto const &file : files) {
            bool try_delete = true;
            do {
                if (!DeleteFileW(file.c_str())) {
                    const DWORD last_error = GetLastError();
                    if (last_error == ERROR_FILE_NOT_FOUND) {
                        // The dll was already removed, exit the loop.
                        try_delete = false;
                        continue;
                    }

                    updateRequired = true;
                    if (last_error == ERROR_SHARING_VIOLATION) { // File in use
                        const int32_t result = popup(L"TRE is unable to remove an old TeamSpeak 3 plugin due to it being in use. Please close any instances of TeamSpeak 3 and click \"Try Again\".\n\nIf you would like to close Arma 3, click Cancel. Press Continue to launch Arma 3 regardless.", POPUP_TITLE_ERROR, MB_CANCELTRYCONTINUE | MB_ICONEXCLAMATION);
                        if (result == IDCANCEL) {
                            TerminateProcess(GetCurrentProcess(), 0);
                            return;
                        } else if (result == IDCONTINUE) {
                            writeOutput(output, outputSize, "[-4,true," + std::to_string(last_error) + "]");
                            return;
                        }
                    } else {
                        // ERROR_ACCESS_DENIED.
                        const std::wstring message = L"TRE was unable to remove an old version of the TeamSpeak 3 plugin. You have two options:\n\n1) Manually delete the following file: \n" + file + L"\n\n2) Restart Steam and Arma 3 as administrator (right click on the shortcut -> run as administrator) and relaunch Arma 3 with TRE loaded. \n\nWould you like to run Arma 3 anyway?";
                        if (popup(message, POPUP_TITLE_ERROR, MB_YESNO | MB_ICONEXCLAMATION) == IDNO) {
                            TerminateProcess(GetCurrentProcess(), 0);
                            return;
                        }
                        writeOutput(output, outputSize, "[-5,true," + std::to_string(last_error) + "]");
                        return;
                    }
                } else {
                    // Successfully deleted the dll.
                    updateRequired = true;
                    try_delete = false;
                    if (!popupLocationNotify) {
                        // Prevent the location from being outputted to the pop-up twice.
                        remove_paths += location + L"\n";
                        popupLocationNotify = true;
                    }
                }
            } while (try_delete);
        }
    }

    if (!updateRequired) { // Plugin already up to date everywhere.
        writeOutput(output, outputSize, "[0]");
        return;
    }

    std::wstringstream ss;
    ss << L"A new version of TRE (" << acre::utf8ToWide(current_version) << L") has been installed!\n";
    ss << L"\n";
    if (!found_paths.empty()) {
        ss << L"The TeamSpeak 3 plugins have been copied to the following location(s):\n" << found_paths;
        ss << L"\n";
    }
    if (!remove_paths.empty()) {
        ss << L"The TeamSpeak 3 plugin has been removed from the following location(s):\n" << remove_paths << L"\n";
        if (found_paths.empty()) {
            ss << L"An update to version is already in:\n" << existing_ts_locations.at(0) << L"\n";
            ss << L"\n";
        }
    }
    ss << L"If this is NOT valid, please uninstall all versions of TeamSpeak 3 and reinstall both it and TRE or copy the plugins manually to your correct installation.\n";
    ss << L"\n";
    ss << L"If this appears to be the correct folder(s) please remember to enable the plugin in TeamSpeak 3!";
    popup(ss.str(), POPUP_TITLE_SUCCESS, MB_OK | MB_ICONINFORMATION);

    std::string paths = acre::wideToUtf8(found_paths);
    std::replace(paths.begin(), paths.end(), '"', '\'');
    writeOutput(output, outputSize, "[1,\"" + paths + "\"]");
}

} // namespace

void __stdcall RVExtension(char *output, int outputSize, const char *function) {
    size_t id_length = 1;
    const std::string functionStr(function);

    if (functionStr.empty()) {
        return;
    }

    if (functionStr.length() > 1) {
        if (isdigit(static_cast<unsigned char>(functionStr[1]))) {
            id_length = 2;
        }
    }

    const std::string id = functionStr.substr(0, id_length);
    std::string params;
    if (functionStr.length() > id_length) {
        params = functionStr.substr(id_length);
    }

    const SteamCommand command = static_cast<SteamCommand>(std::atoi(id.c_str()));

    if (skip_plugin_copy()) {
        return;
    }

    switch (command) {
        case SteamCommand::Check: {
            writeOutput(output, outputSize, "1");
            return;
        }
        case SteamCommand::GetPath: {
            writeOutput(output, outputSize, acre::wideToUtf8(ReadRegValue(HKEY_LOCAL_MACHINE, L"SOFTWARE\\TeamSpeak 3 Client", L"", KEY_WOW64_64KEY)));
            return;
        }
        case SteamCommand::DoCopy: {
            if (params.rfind("VER", 0) == 0) {
                params.erase(0, 3);
            }
            do_copy(output, outputSize, params);
            return;
        }
        default:
            return;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    return TRUE;
}
