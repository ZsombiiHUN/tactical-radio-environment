#include "shared.hpp"
#include "logging.hpp"
#include "arguments.hpp"
#include "controller.hpp"
#include "signal.hpp"
#include "pbo/search.hpp"
#include "Utf8Path.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// Terrain and antennas the way the game provides them: from the PBOs it holds open.
//  - Issue 151: a mod folder with letters outside the system code page, or with a path over 260 characters.
//  - Issue 148: the second mission on a terrain uses the one already in memory.
//  - A terrain that cannot be read must not leave the hills of the previous one in the signal.
// Writes its PBOs into the working directory and removes them again.

// Defined by the DLL's entry file in the game; nothing here waits for a callback
std::function<int(char const *, char const *, char const *)> callbackFunc;

namespace {
    int failures = 0;

    void check(const bool ok_, const std::string &name_) {
        std::cout << (ok_ ? "PASS " : "FAIL ") << name_ << std::endl;
        failures += ok_ ? 0 : 1;
    }

    template <typename T>
    void write_value(std::ostream &stream_, const T value_) {
        stream_.write(reinterpret_cast<const char *>(&value_), sizeof(value_));
    }

    void write_text(std::ostream &stream_, const std::string &text_) {
        stream_.write(text_.c_str(), static_cast<std::streamsize>(text_.size() + 1u));
    }

    constexpr uint32_t edge = 64u;
    constexpr float cell = 50.0f;

    // Unpacked terrain with a ridge of the given height across the middle, from west to east
    std::string make_terrain(const float ridge_) {
        std::ostringstream out(std::ios::binary);
        out.write("8WVR", 4);
        for (int i = 0; i < 4; ++i) {
            write_value(out, edge);
        }
        write_value(out, cell);
        for (uint32_t y = 0u; y < edge; ++y) {
            for (uint32_t x = 0u; x < edge; ++x) {
                write_value(out, y >= 30u && y <= 33u ? ridge_ : 10.0f);
            }
        }
        return out.str();
    }

    // The same gain everywhere, 30 to 90 MHz
    std::string make_antenna() {
        std::ostringstream out(std::ios::binary);
        for (const float value : {30.0f, 90.0f, 10.0f}) {
            write_value(out, value);
        }
        for (const uint32_t value : {7u, 10u, 36u}) {
            write_value(out, value);
        }
        write_value(out, 10.0f);
        write_value(out, 10.0f);
        for (uint32_t i = 0u; i < 7u * 10u * 36u; ++i) {
            write_value(out, 2.0f);
            write_value(out, 0.0f);
        }
        return out.str();
    }

    std::string make_pbo(const std::string &prefix_, const std::vector<std::pair<std::string, std::string>> &files_) {
        std::ostringstream out(std::ios::binary);
        const auto entry = [&out](const std::string &name_, const uint32_t type_, const uint32_t size_) {
            write_text(out, name_);
            write_value(out, type_);
            write_value(out, 0u);
            write_value(out, 0u);
            write_value(out, 0u);
            write_value(out, size_);
        };
        entry("", 0x56657273u, 0u); // "Vers"
        write_text(out, "prefix");
        write_text(out, prefix_);
        write_text(out, "");
        for (const auto &file : files_) {
            entry(file.first, 0u, static_cast<uint32_t>(file.second.size()));
        }
        entry("", 0u, 0u);
        for (const auto &file : files_) {
            out << file.second;
        }
        return out.str();
    }

    // Folders and PBOs of the test. The PBOs stay open, as in the game, until the end.
    class workspace {
    public:
        workspace() {
            wchar_t current[MAX_PATH];
            wchar_t path[MAX_PATH];
            GetCurrentDirectoryW(MAX_PATH, current);
            // The folder can be given by its short name (RUNNER~1 on GitHub), an open file has the full one
            const DWORD length = GetLongPathNameW(current, path, MAX_PATH);
            _root = L"\\\\?\\" + std::wstring(path, length);
        }
        ~workspace() {
            for (const HANDLE file : _files) {
                CloseHandle(file);
            }
            for (auto it = _paths.rbegin(); it != _paths.rend(); ++it) {
                if (!DeleteFileW(it->c_str())) {
                    RemoveDirectoryW(it->c_str());
                }
            }
        }
        std::wstring folder(const std::wstring &parent_, const std::wstring &name_) {
            const std::wstring path = (parent_.empty() ? _root : parent_) + L"\\" + name_;
            check(CreateDirectoryW(path.c_str(), nullptr) != 0, "create a folder");
            _paths.push_back(path);
            return path;
        }
        HANDLE pbo(const std::wstring &folder_, const std::string &content_) {
            const std::wstring path = folder_ + L"\\terrain.pbo";
            const HANDLE out = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            DWORD written = 0;
            const bool ok = out != INVALID_HANDLE_VALUE
                && WriteFile(out, content_.data(), static_cast<DWORD>(content_.size()), &written, nullptr) && written == content_.size();
            CloseHandle(out);
            _paths.push_back(path);
            const HANDLE in = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            check(ok && in != INVALID_HANDLE_VALUE, "write a PBO and keep it open");
            _files.push_back(in);
            check(acre::utf8ToWide(acre::pbo::path_from_handle(in)) == path, "path of the open PBO, " + std::to_string(path.size()) + " characters");
            return in;
        }
    private:
        std::wstring _root;
        std::vector<std::wstring> _paths;
        std::vector<HANDLE> _files;
    };

    // Level of a 5 W, 50 MHz link from south to north across the ridge
    float link_level(acre::signal::controller &signal_) {
        const acre::arguments link(std::string("0,link,1600,500,12,0,1,0,test_antenna,1600,2700,12,0,1,0,test_antenna,50,5000,1,0,0,0,")
            + "10,0,0,0,0,0,0,10,0,0,0,0,0,0,0,0,1,0,0,1");
        std::string result;
        signal_.process(link, result);
        const size_t comma = result.find(',');
        return comma == std::string::npos ? 0.0f : static_cast<float>(std::atof(result.c_str() + comma + 1u));
    }

    std::string load(acre::signal::controller &signal_, const std::string &path_) {
        std::string result;
        signal_.load(acre::arguments(path_ + ",5,"), result);
        return result;
    }
}

int main() {
    acre::logging::open_console();
    {
        workspace files;
        const std::wstring letters = files.folder(L"", L"@tre \u0171\u0151 \u041E\u043F\u0435\u0440\u0430\u0446\u0438\u044F \u7121\u7DDA");
        files.pbo(letters, make_pbo("tre_test\\letters", {{"hills.wrp", make_terrain(300.0f)}, {"antenna.aba", make_antenna()}}));
        std::wstring deep = files.folder(L"", L"@tre_long");
        for (int i = 0; i < 6; ++i) {
            deep = files.folder(deep, std::wstring(60, L'a' + static_cast<wchar_t>(i)));
        }
        files.pbo(deep, make_pbo("tre_test\\deep", {{"flat.wrp", make_terrain(10.0f)}, {"broken.wrp", "OPRW"}}));
        const std::wstring plain = files.folder(L"", L"@tre_plain");
        files.pbo(plain, make_pbo("tre_test\\plain", {{"low.wrp", make_terrain(60.0f)}}));

        acre::signal::controller &signal = *new acre::signal::controller(); // never deleted, like in the game
        check(acre::signal::antenna_library::get().load_antenna("test_antenna", "tre_test\\letters\\antenna.aba"), "antenna from a folder with unusual letters");
        const float no_map = link_level(signal);
        check(no_map < 0.0f && no_map > -500.0f, "signal without a terrain (" + std::to_string(no_map) + " dBm)");

        check(load(signal, "\\tre_test\\letters\\hills.wrp") == "0", "terrain from a folder with unusual letters");
        const float hills = link_level(signal);
        check(hills < no_map - 10.0f, "its ridge weakens the signal (" + std::to_string(hills) + " dBm)");

        acre::signal::map_p first, second;
        bool loaded = false;
        auto &maps = acre::signal::map_loader::get();
        check(maps.get_map("\\tre_test\\letters\\hills.wrp", first, loaded) == acre::wrp::LandscapeResult::Success && loaded, "second mission on the same terrain does not read it again");
        check(maps.get_map("\\tre_test\\letters\\hills.wrp", second, loaded) == acre::wrp::LandscapeResult::Success && first == second && first, "and gets the same terrain");
        check(load(signal, "\\tre_test\\letters\\hills.wrp") == "0" && link_level(signal) == hills && first->getMapClimate() == acre::signal::MapClimate::continentalTemperate,
            "same signal and climate on the kept terrain");

        check(load(signal, "\\tre_test\\deep\\flat.wrp") == "0", "terrain from a path over 260 characters");
        const float flat = link_level(signal);
        check(flat > hills + 10.0f, "changing terrain changes the signal (" + std::to_string(flat) + " dBm)");
        check(load(signal, "\\tre_test\\plain\\low.wrp") == "0", "terrain from a normal folder");
        check(load(signal, "\\tre_test\\letters\\hills.wrp") == "0" && link_level(signal) == hills, "going back gives the first signal again");

        check(load(signal, "\\tre_test\\missing.wrp") == "-2" && link_level(signal) == no_map, "an unreadable terrain means straight ground, not the last terrain's hills");
        check(maps.get_map("\\tre_test\\missing.wrp", second, loaded) == acre::wrp::LandscapeResult::Failure && !loaded && !second, "a failed terrain is tried again");
        check(load(signal, "\\tre_test\\letters\\hills.wrp") == "0" && link_level(signal) == hills, "a good terrain works after a failed one");
    }
    std::cout << (failures == 0 ? "All terrain loading checks passed" : "Terrain loading checks FAILED") << std::endl;
    // The controller's worker thread is still waiting for work: leave without running static destructors
    std::cout.flush();
    std::_Exit(failures == 0 ? 0 : 1);
}
