#pragma once

// UTF-8 <-> UTF-16 helpers for file paths.
// Windows "A" functions interpret narrow strings in the system ANSI code page, so a path
// with characters outside it (e.g. accented letters in the user folder name) breaks. Keep paths as
// UTF-8 in std::string and convert to wide strings for every Windows or file stream call.

// The Arma extension has Windows.h already, without the socket headers compat.h adds
#ifndef _WINDOWS_
    #include "compat.h"
#endif

#include <string>

namespace acre {

inline std::wstring utf8ToWide(const std::string &text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int32_t size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int32_t>(text.size()), nullptr, 0);
    if (size <= 0) {
        return std::wstring();
    }
    std::wstring result(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int32_t>(text.size()), &result[0], size);
    return result;
}

inline std::string wideToUtf8(const std::wstring &text) {
    if (text.empty()) {
        return std::string();
    }
    const int32_t size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int32_t>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        return std::string();
    }
    std::string result(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int32_t>(text.size()), &result[0], size, nullptr, nullptr);
    return result;
}

} // namespace acre
