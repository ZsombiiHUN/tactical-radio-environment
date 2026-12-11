// Checks how the TeamSpeak plugin shows who has TRE (ACRE2Shared/TrePresence.h): what it writes into the client's
// meta data, how it reads other clients' meta data (TRE, older TRE, ACRE2, nothing) and the texts it shows.

#include "TrePresence.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace tre::presence;

namespace {
    int g_failures = 0;
    int g_checks = 0;

    void check(const bool ok, const char *const what) {
        ++g_checks;
        if (!ok) {
            ++g_failures;
        }
        std::printf("%s %s\n", ok ? "[ok]  " : "[FAIL]", what);
    }

    bool contains(const std::string &text, const std::string &part) {
        return text.find(part) != std::string::npos;
    }

    std::string wrap(const std::string &block) {
        return std::string("other plugin data") + kStart + block + kEnd + "more";
    }
}

int main() {
    const std::string mine = "0.1.2.1";

    // What this plugin writes reads back as itself.
    {
        const std::string metadata = wrap(buildMetadata(mine, true, true));
        const Peer peer = parsePeer(metadata.c_str());
        check(peer.kind == Kind::tre, "own meta data reads back as TRE");
        check(peer.version == mine, "own meta data keeps the version");
        check(peer.inArma == Flag::yes && peer.headphoneAudio == Flag::yes, "own meta data keeps in-Arma and 3D audio");
        const Peer off = parsePeer(wrap(buildMetadata(mine, false, false)).c_str());
        check(off.inArma == Flag::no && off.headphoneAudio == Flag::no, "own meta data keeps 'not in Arma' and '3D audio off'");
        check(buildMetadata(mine, true, true).rfind("Version: 0.1.2.1\nArma Connected: Yes", 0) == 0,
            "first two lines stay what older TRE and ACRE2 versions show");
        // Older TRE and ACRE2 plugins print "<block>\n" into 128 bytes with _snprintf_s: longer ends TeamSpeak.
        check(buildMetadata("99999.99999.99999.99999", false, false).size() + 2 <= 128,
            "meta data fits older plugins' 128-byte info buffer, even with a long version");
        check(peer.radioBackground == Flag::yes, "own meta data says it understands the radio background");
    }

    // Radio background: only sent when every TRE listener understands it and the codec carries it.
    {
        const Peer current = parsePeer(wrap(buildMetadata(mine, true, true)).c_str());
        const Peer older = parsePeer(wrap("Version: 1.0.0.3\nArma Connected: Yes\nMod: TRE\n3D Audio: On").c_str());
        const Peer acre = parsePeer(wrap("Version: 2.12.0.1060\nArma Connected: Yes").c_str());
        check(older.radioBackground == Flag::unknown, "radio background: TRE 1.0 does not say it understands it");
        check(listenersUnderstandBackground({current, current}), "radio background: sent when every listener has a TRE that understands it");
        check(!listenersUnderstandBackground({current, older}), "radio background: one listener with TRE 1.0 stops it (they would hear a hiss)");
        check(listenersUnderstandBackground({current, acre, Peer{}}), "radio background: ACRE2 and no-TRE clients do not stop it");
        check(listenersUnderstandBackground({}), "radio background: alone in the channel is fine");
        check(!codecCarriesBackground(kCodecOpusVoice, 4) && codecCarriesBackground(kCodecOpusVoice, 5) && codecCarriesBackground(kCodecOpusVoice, 10),
            "radio background: Opus Voice from quality 5");
        check(!codecCarriesBackground(kCodecOpusMusic, 2) && codecCarriesBackground(kCodecOpusMusic, 3), "radio background: Opus Music from quality 3");
        check(!codecCarriesBackground(0, 10) && !codecCarriesBackground(3, 10), "radio background: never on Speex or CELT");
    }

    // Other clients.
    {
        const Peer oldTre = parsePeer(wrap("Version: 0.1.1.0\nArma Connected: No").c_str());
        check(oldTre.kind == Kind::tre && oldTre.inArma == Flag::no && oldTre.headphoneAudio == Flag::unknown,
            "TRE 0.1.1 (no 'Mod:' line) is recognised as TRE");
        const Peer firstTre = parsePeer(wrap("Version: 0.1.0.0").c_str());
        check(firstTre.kind == Kind::tre && firstTre.inArma == Flag::unknown, "TRE's first message (version only) is TRE");
        const Peer acre = parsePeer(wrap("Version: 2.12.0.1060\r\nArma Connected: Yes").c_str());
        check(acre.kind == Kind::acre2 && acre.version == "2.12.0.1060" && acre.inArma == Flag::yes, "ACRE2 is recognised as ACRE2");
        check(parsePeer(nullptr).kind == Kind::none, "no meta data: no TRE");
        check(parsePeer("").kind == Kind::none, "empty meta data: no TRE");
        check(parsePeer("<ACRE>Version: 0.1.2.1").kind == Kind::none, "unfinished block: no TRE");
        check(parsePeer("something else entirely").kind == Kind::none, "other plugins' meta data: no TRE");
    }

    // Versions.
    {
        check(compareVersions("0.1.2.1", "0.1.2.7") == 0, "build number is ignored");
        check(compareVersions("0.1.1.0", "0.1.2.1") == -1, "older version");
        check(compareVersions("0.2.0.0", "0.1.12.0") == 1, "newer version (numbers, not text)");
        check(compareVersions("garbage", "0.1.2.1") == 0, "unreadable version gives no warning");
        check(shortVersion("0.1.2.1") == "0.1.2", "short version");
    }

    // Info panel.
    {
        const std::string tre = infoText(parsePeer(wrap(buildMetadata(mine, true, true)).c_str()), mine, false);
        check(contains(tre, "TRE installed") && contains(tre, "v0.1.2") && contains(tre, "In Arma: [color=#2ecc71]yes"),
            "info panel: TRE, version, in Arma");
        check(!contains(tre, "Different TRE version"), "info panel: same version gives no warning");
        const std::string older = infoText(parsePeer(wrap("Version: 0.1.1.0\nArma Connected: No").c_str()), mine, false);
        check(contains(older, "they should update"), "info panel: older version tells them to update");
        check(!contains(older, "3D headphone audio"), "info panel: unknown 3D audio is left out");
        const std::string newer = infoText(parsePeer(wrap(buildMetadata("0.2.0.0", false, false)).c_str()), mine, false);
        check(contains(newer, "you should update") && contains(newer, "3D headphone audio: off"), "info panel: newer version tells you to update");
        const std::string self = infoText(parsePeer(wrap(buildMetadata(mine, false, true)).c_str()), mine, true);
        check(contains(self, "you") && !contains(self, "Different TRE version"), "info panel: own client");
        check(contains(infoText(Peer{}, mine, false), "TRE not installed"), "info panel: no TRE");
        check(contains(infoText(parsePeer(wrap("Version: 2.12.0.1060").c_str()), mine, false), "ACRE2, not TRE"), "info panel: ACRE2");
        int open = 0;
        for (const std::string &text : {tre, older, newer, self}) {
            size_t pos = 0;
            while ((pos = text.find("[color=", pos)) != std::string::npos) { ++open; ++pos; }
            pos = 0;
            while ((pos = text.find("[/color]", pos)) != std::string::npos) { --open; ++pos; }
        }
        check(open == 0, "info panel: every color tag is closed");
    }

    // Channel check.
    {
        const std::vector<std::pair<std::string, Peer>> clients = {
            {"Alpha [1-1]", parsePeer(wrap(buildMetadata(mine, true, true)).c_str())},
            {"Bravo", parsePeer(wrap("Version: 0.1.1.0\nArma Connected: No").c_str())},
            {"Charlie", parsePeer(wrap("Version: 2.12.0.1060\nArma Connected: Yes").c_str())},
            {"Delta", Peer{}},
        };
        const std::vector<std::string> lines = channelReport("Ops [main]", clients, mine);
        check(lines.size() == 5, "channel check: a summary and one line per client");
        check(contains(lines[0], "2 of 4 have TRE") && contains(lines[0], "1 in Arma"), "channel check: counts");
        check(contains(lines[0], "Ops (main)") && contains(lines[1], "Alpha (1-1)"), "channel check: brackets in names cannot break the BBCode");
        check(contains(lines[2], "different version"), "channel check: different version is marked");
        check(contains(lines[3], "ACRE2, not TRE") && contains(lines[4], "no TRE"), "channel check: ACRE2 and no TRE");
        const std::vector<std::string> all = channelReport("Ops", {clients[0]}, mine);
        check(contains(all[0], "[color=#2ecc71]1 of 1 have TRE"), "channel check: everyone has TRE is green");
        const std::vector<std::string> empty = channelReport("Lobby", {}, mine);
        check(empty.size() == 1 && contains(empty[0], "nobody to check") && !contains(empty[0], "0 of 0"),
            "channel check: an empty or unsubscribed channel says so instead of a green '0 of 0'");
    }

    std::printf("\n%d of %d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
