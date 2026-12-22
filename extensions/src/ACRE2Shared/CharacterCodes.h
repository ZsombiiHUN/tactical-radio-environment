#pragma once
// Text the game sends as character codes: "79 112 115" is "Ops".
//
// Messages from the game are plain ASCII with commas between the parameters. Text that players type, such as a
// channel name or password, can contain commas and any letter, so the game sends its codes (SQF toArray) instead.
//
// Standard library only, so the tests can use it without TeamSpeak.

#include <cstdint>
#include <string>
#include <string_view>

namespace tre {

    // Decodes character codes separated by single spaces to UTF-8. Characters above U+FFFF may come as one code or as
    // a UTF-16 surrogate pair. False, with text unchanged, when the codes are not valid text.
    inline bool decodeCharacterCodes(const std::string_view codes, std::string &text) {
        std::string result;
        std::uint32_t high = 0; // first half of a surrogate pair, waiting for the second
        size_t pos = 0;
        while (pos < codes.size()) {
            std::uint32_t code = 0;
            const size_t start = pos;
            for (; pos < codes.size() && codes[pos] != ' '; ++pos) {
                if (codes[pos] < '0' || codes[pos] > '9') {
                    return false;
                }
                code = code * 10U + static_cast<std::uint32_t>(codes[pos] - '0');
                if (code > 0x10FFFFU) {
                    return false;
                }
            }
            if (pos == start || code == 0U) {
                return false;
            }
            if (pos < codes.size() && ++pos == codes.size()) {
                return false; // ends with a space
            }

            const bool isLow = code >= 0xDC00U && code <= 0xDFFFU;
            if (isLow != (high != 0U)) {
                return false; // half a surrogate pair
            }
            if (code >= 0xD800U && code <= 0xDBFFU) {
                high = code;
                continue;
            }
            if (isLow) {
                code = 0x10000U + ((high - 0xD800U) << 10U) + (code - 0xDC00U);
                high = 0;
            }

            if (code < 0x80U) {
                result += static_cast<char>(code);
            } else if (code < 0x800U) {
                result += static_cast<char>(0xC0U | (code >> 6U));
                result += static_cast<char>(0x80U | (code & 0x3FU));
            } else if (code < 0x10000U) {
                result += static_cast<char>(0xE0U | (code >> 12U));
                result += static_cast<char>(0x80U | ((code >> 6U) & 0x3FU));
                result += static_cast<char>(0x80U | (code & 0x3FU));
            } else {
                result += static_cast<char>(0xF0U | (code >> 18U));
                result += static_cast<char>(0x80U | ((code >> 12U) & 0x3FU));
                result += static_cast<char>(0x80U | ((code >> 6U) & 0x3FU));
                result += static_cast<char>(0x80U | (code & 0x3FU));
            }
        }
        if (high != 0U) {
            return false;
        }
        text = result;
        return true;
    }
}
