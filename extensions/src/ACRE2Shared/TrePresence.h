#pragma once
// Shows in TeamSpeak who has TRE: what the plugin puts in the client's meta data, how it reads it back from other
// clients, and the text for TeamSpeak's info panel and the channel check. Standard library only, so the tests can
// use it without TeamSpeak.

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace tre::presence {

    // The block in CLIENT_META_DATA that holds our data. ACRE2 uses the same block, so TRE writes "Mod: TRE" in it.
    constexpr const char *kStart = "<ACRE>";
    constexpr const char *kEnd = "</ACRE>";

    enum class Kind { none, acre2, tre };
    enum class Flag { unknown, no, yes };

    struct Peer {
        Kind kind = Kind::none;
        std::string version; // as written, for example "0.1.2.1"; empty when not known
        Flag inArma = Flag::unknown;
        Flag headphoneAudio = Flag::unknown;
        Flag radioBackground = Flag::unknown; // can take the radio background band apart (TRE 1.1+)
    };

    // What this plugin writes between kStart and kEnd. The first two lines are the ones every TRE and ACRE2 version
    // wrote, so older versions still show something sensible. Keep it well under 127 characters: older TRE and ACRE2
    // plugins copy it into a 128-byte buffer with _snprintf_s, which ends the TeamSpeak process when it does not fit.
    inline std::string buildMetadata(const std::string &version, const bool inArma, const bool headphoneAudio) {
        std::string text = "Version: " + version;
        text += inArma ? "\nArma Connected: Yes" : "\nArma Connected: No";
        text += "\nMod: TRE";
        text += headphoneAudio ? "\n3D Audio: On" : "\n3D Audio: Off";
        // This plugin understands the radio background band (RadioBackground.h); talkers only send it when every
        // TRE listener in the channel says so
        text += "\nRadio Background: Yes";
        return text;
    }

    // TeamSpeak codec IDs (CHANNEL_CODEC)
    constexpr int kCodecOpusVoice = 4;
    constexpr int kCodecOpusMusic = 5;

    // Whether the channel's codec carries the radio background band (above 11 kHz) well enough. Tested with libopus:
    // Opus Voice from quality 5 (about 25 kbit/s) keeps the game sound more than 45 dB out of the voice; Opus Music
    // has more bits per quality step.
    inline bool codecCarriesBackground(const int codec, const int quality) {
        if (codec == kCodecOpusVoice) {
            return quality >= 5;
        }
        if (codec == kCodecOpusMusic) {
            return quality >= 3;
        }
        return false;
    }

    // Whether the radio background may be sent to these listeners: every one with TRE must understand it. Clients
    // without TRE or with ACRE2 hear TRE players neither way.
    inline bool listenersUnderstandBackground(const std::vector<Peer> &listeners) {
        for (const Peer &peer : listeners) {
            if (peer.kind == Kind::tre && peer.radioBackground != Flag::yes) {
                return false;
            }
        }
        return true;
    }

    namespace detail {
        // The rest of the line after "key", or empty when the key is not there.
        inline bool lineValue(const std::string &block, const std::string &key, std::string &value) {
            size_t pos = 0;
            while (pos <= block.size()) {
                const size_t end = block.find('\n', pos);
                const std::string line = block.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
                if (line.compare(0, key.size(), key) == 0) {
                    value = line.substr(key.size());
                    while (!value.empty() && (value.back() == '\r' || value.back() == ' ')) {
                        value.pop_back();
                    }
                    return true;
                }
                if (end == std::string::npos) {
                    break;
                }
                pos = end + 1;
            }
            return false;
        }

        inline Flag yesNo(const std::string &block, const std::string &key, const char *yes, const char *no) {
            std::string value;
            if (!lineValue(block, key, value)) {
                return Flag::unknown;
            }
            if (value == yes) {
                return Flag::yes;
            }
            if (value == no) {
                return Flag::no;
            }
            return Flag::unknown;
        }

        // Up to three numbers of a version ("0.1.2.1" -> 0, 1, 2); false when it does not start with a number.
        inline bool versionParts(const std::string &version, int parts[3]) {
            parts[0] = parts[1] = parts[2] = 0;
            size_t pos = 0;
            for (int i = 0; i < 3; ++i) {
                if (pos >= version.size() || version[pos] < '0' || version[pos] > '9') {
                    return i > 0;
                }
                int number = 0;
                while (pos < version.size() && version[pos] >= '0' && version[pos] <= '9' && number < 100000) {
                    number = number * 10 + (version[pos] - '0');
                    ++pos;
                }
                parts[i] = number;
                if (pos < version.size() && version[pos] == '.') {
                    ++pos;
                } else {
                    return true;
                }
            }
            return true;
        }

        // Nicknames and channel names go into BBCode: brackets would start a tag.
        inline std::string plain(const std::string &text) {
            std::string out;
            out.reserve(text.size());
            for (const char c : text) {
                out += (c == '[') ? '(' : (c == ']') ? ')' : c;
            }
            return out;
        }

        constexpr const char *kDot = "\xE2\x97\x8F";      // ●
        constexpr const char *kWarning = "\xE2\x96\xB2";  // ▲
        constexpr const char *kSeparator = " \xC2\xB7 "; // ·
        constexpr const char *kGreen = "#2ecc71";
        constexpr const char *kAmber = "#f39c12";
        constexpr const char *kRed = "#e74c3c";
        constexpr const char *kGrey = "#95a5a6";

        inline std::string colored(const char *color, const std::string &text) {
            return std::string("[color=") + color + "]" + text + "[/color]";
        }
    }

    // Reads another client's CLIENT_META_DATA (null when TeamSpeak has none).
    inline Peer parsePeer(const char *metadata) {
        Peer peer;
        if (metadata == nullptr) {
            return peer;
        }
        const std::string all = metadata;
        const size_t start = all.find(kStart);
        if (start == std::string::npos) {
            return peer;
        }
        const size_t from = start + std::char_traits<char>::length(kStart);
        const size_t end = all.find(kEnd, from);
        if (end == std::string::npos) {
            return peer;
        }
        const std::string block = all.substr(from, end - from);

        detail::lineValue(block, "Version: ", peer.version);
        std::string mod;
        detail::lineValue(block, "Mod: ", mod);
        int parts[3];
        if (mod == "TRE") {
            peer.kind = Kind::tre;
        } else if (!mod.empty()) {
            peer.kind = Kind::acre2;
        } else {
            // Before "Mod:" was written: TRE versions start at 0, ACRE2 versions at 2.
            peer.kind = (detail::versionParts(peer.version, parts) && parts[0] == 0) ? Kind::tre : Kind::acre2;
        }
        peer.inArma = detail::yesNo(block, "Arma Connected: ", "Yes", "No");
        peer.headphoneAudio = detail::yesNo(block, "3D Audio: ", "On", "Off");
        peer.radioBackground = detail::yesNo(block, "Radio Background: ", "Yes", "No");
        return peer;
    }

    // -1 when a is older than b, 0 when it is the same release (build numbers are ignored), 1 when newer.
    // Versions that cannot be read count as the same, so no false warning is shown.
    inline int compareVersions(const std::string &a, const std::string &b) {
        int pa[3];
        int pb[3];
        if (!detail::versionParts(a, pa) || !detail::versionParts(b, pb)) {
            return 0;
        }
        for (int i = 0; i < 3; ++i) {
            if (pa[i] != pb[i]) {
                return pa[i] < pb[i] ? -1 : 1;
            }
        }
        return 0;
    }

    // "0.1.2.1" -> "0.1.2"
    inline std::string shortVersion(const std::string &version) {
        int parts[3];
        if (!detail::versionParts(version, parts)) {
            return version;
        }
        return std::to_string(parts[0]) + "." + std::to_string(parts[1]) + "." + std::to_string(parts[2]);
    }

    // The text of TeamSpeak's info panel for a client (BBCode).
    inline std::string infoText(const Peer &peer, const std::string &myVersion, const bool isSelf) {
        using namespace detail;
        std::string text;
        switch (peer.kind) {
        case Kind::none:
            text = colored(kRed, kDot) + " [b]TRE not installed[/b]\n";
            text += colored(kGrey, isSelf ? "The TRE plugin is not running." : "No TRE plugin is running in their TeamSpeak.");
            return text;
        case Kind::acre2:
            text = colored(kAmber, kDot) + " [b]ACRE2, not TRE[/b]";
            if (!peer.version.empty()) {
                text += kSeparator + plain(peer.version);
            }
            text += "\n" + colored(kGrey, "TRE and ACRE2 players cannot hear each other on the radio or in direct speech.");
            return text;
        case Kind::tre:
            break;
        }

        text = colored(kGreen, kDot) + " [b]TRE installed[/b]";
        if (!peer.version.empty()) {
            text += std::string(kSeparator) + "v" + plain(shortVersion(peer.version));
        }
        if (isSelf) {
            text += std::string(kSeparator) + "you";
        }
        if (peer.inArma != Flag::unknown) {
            text += "\nIn Arma: " + (peer.inArma == Flag::yes ? colored(kGreen, "yes") : colored(kGrey, "no"));
        }
        if (peer.headphoneAudio != Flag::unknown) {
            text += "\n3D headphone audio: " + std::string(peer.headphoneAudio == Flag::yes ? "on" : "off");
        }
        if (!isSelf && !peer.version.empty()) {
            const int order = compareVersions(peer.version, myVersion);
            if (order != 0) {
                text += "\n" + colored(kAmber, std::string(kWarning) + " Different TRE version from yours (v" + plain(shortVersion(myVersion)) + "): "
                    + (order < 0 ? "they should update." : "you should update."));
            }
        }
        return text;
    }

    // The channel check printed to the chat tab: a summary line, then one line per client (BBCode).
    inline std::vector<std::string> channelReport(const std::string &channelName, const std::vector<std::pair<std::string, Peer>> &clients,
        const std::string &myVersion) {
        using namespace detail;
        int withTre = 0;
        int inArma = 0;
        for (const auto &client : clients) {
            if (client.second.kind == Kind::tre) {
                ++withTre;
                if (client.second.inArma == Flag::yes) {
                    ++inArma;
                }
            }
        }
        const int total = static_cast<int>(clients.size());
        std::vector<std::string> lines;
        if (total == 0) {
            // TeamSpeak only lists the clients of channels you are subscribed to.
            lines.push_back("[b]TRE check" + std::string(kSeparator) + plain(channelName) + "[/b]: "
                + colored(kGrey, "nobody to check. If people are in this channel, subscribe to it first."));
            return lines;
        }
        lines.push_back("[b]TRE check" + std::string(kSeparator) + plain(channelName) + "[/b]: "
            + colored(withTre == total ? kGreen : kAmber, std::to_string(withTre) + " of " + std::to_string(total) + " have TRE")
            + kSeparator + std::to_string(inArma) + " in Arma");
        for (const auto &client : clients) {
            const Peer &peer = client.second;
            std::string line;
            if (peer.kind == Kind::tre) {
                const bool sameVersion = peer.version.empty() || compareVersions(peer.version, myVersion) == 0;
                line = colored(sameVersion ? kGreen : kAmber, kDot) + " " + plain(client.first);
                if (!peer.version.empty()) {
                    line += std::string(kSeparator) + "v" + plain(shortVersion(peer.version));
                }
                if (!sameVersion) {
                    line += " " + colored(kAmber, "(different version)");
                }
                if (peer.inArma == Flag::yes) {
                    line += std::string(kSeparator) + "in Arma";
                }
            } else if (peer.kind == Kind::acre2) {
                line = colored(kAmber, kDot) + " " + plain(client.first) + kSeparator + colored(kAmber, "ACRE2, not TRE");
            } else {
                line = colored(kRed, kDot) + " " + plain(client.first) + kSeparator + colored(kRed, "no TRE");
            }
            lines.push_back(line);
        }
        return lines;
    }
}
