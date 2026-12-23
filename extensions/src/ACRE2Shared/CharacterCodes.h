#pragma once
// Text the game sends as character codes: "79 112 115" is "Ops".
//
// Messages from the game are plain ASCII with commas between the parameters. Text that players type, such as a
// channel name or password, can contain commas and any letter, so the game sends its codes (SQF toArray) instead.
//
// Standard library only, so the tests can use it without TeamSpeak.

#include <cstdint>
#include <string>

namespace tre {

    // Decodes character codes separated by single spaces to UTF-8. Characters above U+FFFF may come as one code or as
    // a UTF-16 surrogate pair. False, with text unchanged, when the codes are not valid text.
    inline bool decodeCharacterCodes(const std::string &codes, std::string &text) {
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

    // The other way round, for names the plugin sends to the game (SQF toString): UTF-8 to character codes separated by
    // single spaces. SQF works in UTF-16, so a letter above U+FFFF becomes the two halves of its surrogate pair. Bytes that are not valid UTF-8 become a question mark.
    inline std::string encodeCharacterCodes(const std::string &text) {
        std::string result;
        size_t pos = 0;
        while (pos < text.size()) {
            const std::uint32_t lead = static_cast<unsigned char>(text[pos]);
            const size_t length = lead < 0x80U ? 1U : (lead >> 5U) == 0x6U ? 2U : (lead >> 4U) == 0xEU ? 3U : (lead >> 3U) == 0x1EU ? 4U : 0U;
            std::uint32_t code = length < 2U ? lead : lead & (0x7FU >> length);
            bool valid = length > 0U && pos + length <= text.size();
            for (size_t i = 1; valid && i < length; ++i) {
                const std::uint32_t next = static_cast<unsigned char>(text[pos + i]);
                valid = (next >> 6U) == 0x2U;
                code = (code << 6U) | (next & 0x3FU);
            }
            // Not longer than needed, not half a surrogate pair, not past the last character
            static const std::uint32_t smallest[] = {0U, 1U, 0x80U, 0x800U, 0x10000U};
            valid = valid && code >= smallest[length] && code <= 0x10FFFFU && !(code >= 0xD800U && code <= 0xDFFFU);
            if (!result.empty()) {
                result += ' ';
            }
            if (!valid) {
                code = static_cast<std::uint32_t>('?');
            }
            if (code >= 0x10000U) {
                code -= 0x10000U;
                result += std::to_string(0xD800U + (code >> 10U)) + ' ' + std::to_string(0xDC00U + (code & 0x3FFU));
            } else {
                result += std::to_string(code);
            }
            pos += valid ? length : 1U;
        }
        return result;
    }
}
