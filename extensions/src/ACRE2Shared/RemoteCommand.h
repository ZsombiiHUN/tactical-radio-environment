#pragma once
// Which plugin commands from other TeamSpeak clients the plugin accepts.
//
// Other clients' TRE plugins send their speaking state through TeamSpeak plugin commands. Anyone on the TeamSpeak
// server can send a plugin command, so only the commands TRE itself sends between clients are accepted, and only
// when they are about the client that sent them. Everything else (moving channels, muting, settings, sounds) may
// only come from the local game through the named pipe.
//
// Standard library only, so the tests can use it without TeamSpeak.

#include <cstdint>
#include <string_view>

namespace tre::remote {

    // The commands TRE plugins send to each other. The first parameter of each is the sender's TeamSpeak client ID.
    constexpr std::string_view kAllowedCommands[] = {
        "ext_remoteStartSpeaking",
        "ext_remoteStopSpeaking",
        "ext_handleGetClientID",
        "ext_reset",
    };

    inline bool isAllowedCommand(const std::string_view name) {
        for (const std::string_view allowed : kAllowedCommands) {
            if (name == allowed) {
                return true;
            }
        }
        return false;
    }

    // The client ID in the first parameter of a "procedure:param,param," command: decimal digits only, in range of
    // a TeamSpeak client ID. False when it is missing or not a plain number.
    inline bool senderId(const std::string_view command, std::uint32_t &id) {
        const size_t colon = command.find(':');
        if (colon == std::string_view::npos) {
            return false;
        }
        const std::string_view rest = command.substr(colon + 1);
        const std::string_view first = rest.substr(0, rest.find(','));
        if (first.empty() || first.size() > 5) {
            return false;
        }
        std::uint32_t value = 0;
        for (const char c : first) {
            if (c < '0' || c > '9') {
                return false;
            }
            value = value * 10U + static_cast<std::uint32_t>(c - '0');
        }
        if (value > 0xFFFFU) {
            return false;
        }
        id = value;
        return true;
    }

    // True when a plugin command from another client may run.
    // invokerKnown: TeamSpeak said who sent it (plugin API 23 and newer); the command must then be about that client.
    inline bool accept(const char *const command, const bool invokerKnown, const std::uint32_t invokerId) {
        if (command == nullptr) {
            return false;
        }
        const std::string_view text(command);
        const size_t colon = text.find(':');
        if (colon == std::string_view::npos || !isAllowedCommand(text.substr(0, colon))) {
            return false;
        }
        std::uint32_t id = 0;
        if (!senderId(text, id)) {
            return false;
        }
        return !invokerKnown || id == invokerId;
    }
}
