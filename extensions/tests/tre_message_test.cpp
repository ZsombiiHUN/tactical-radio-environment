// Checks how the TeamSpeak plugin treats messages it did not create itself:
//  - which plugin commands from other TeamSpeak clients it accepts (ACRE2Shared/RemoteCommand.h),
//  - that text sent as character codes arrives as UTF-8 (ACRE2Shared/CharacterCodes.h),
//  - that a lost, late or repeated start of speaking does not silence a talker (ACRE2Shared/TalkerState.h),
//  - that missing or malformed parameters read as empty values instead of null (CTextMessage, IMessage).

#include "CharacterCodes.h"
#include "RemoteCommand.h"
#include "TalkerState.h"
#include "TextMessage.h"

#include <algorithm>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using tre::remote::accept;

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

    // CTextMessage parses a mutable copy, like the plugin does
    CTextMessage parse(const std::string &text) {
        std::string copy = text;
        return CTextMessage(&copy[0], copy.size());
    }
}

int main() {
    // What TRE plugins send each other is accepted from the client it is about.
    {
        check(accept("ext_remoteStartSpeaking:12,0,2:3,1,ACRE_PRC152_ID_1,1.000000,", true, 12), "start speaking from its sender");
        check(accept("ext_remoteStopSpeaking:12,2:3,", true, 12), "stop speaking from its sender");
        check(accept("ext_handleGetClientID:12,2:3,", true, 12), "client ID from its sender");
        check(accept("ext_reset:12,", true, 12), "reset from its sender");
        check(accept("ext_reset:12,", false, 0), "sender unknown (old TeamSpeak): the command name still has to match");
    }

    // A client cannot speak, reset or claim a unit for someone else.
    {
        check(!accept("ext_remoteStartSpeaking:12,0,2:3,1,radio,1.0,", true, 13), "start speaking for another client is ignored");
        check(!accept("ext_handleGetClientID:12,2:3,", true, 13), "client ID for another client is ignored");
        check(!accept("ext_reset:12,", true, 13), "reset for another client is ignored");
    }

    // Commands only the local game may send are never accepted from other clients.
    {
        const char *const local[] = {
            "setTs3ChannelDetails:Ops,secret,Server,",
            "setMuted:12,1,",
            "setSetting:disableHrtf,1,",
            "loadSound:x,1,1,AAAA,",
            "playLoadedSound:x,0,0,0,0,1,0,1,0,",
            "updateSpeakingData:r,12,0,1,",
            "localMute:1,",
            "setPTTKeys:a,1,0,0,0,",
            "ping:",
        };
        bool allIgnored = true;
        for (const char *const command : local) {
            allIgnored = allIgnored && !accept(command, true, 12) && !accept(command, false, 0);
        }
        check(allIgnored, "game-only commands from other clients are ignored");
    }

    // Malformed commands are ignored.
    {
        check(!accept(nullptr, false, 0), "null command");
        check(!accept("", false, 0), "empty command");
        check(!accept("ext_reset", false, 0), "no colon");
        check(!accept("ext_reset:", false, 0), "no sender ID");
        check(!accept("ext_reset:,", false, 0), "empty sender ID");
        check(!accept("ext_reset:12a,", false, 0), "sender ID that is not a number");
        check(!accept("ext_reset:-1,", false, 0), "negative sender ID");
        check(!accept("ext_reset:65536,", true, 0), "sender ID out of TeamSpeak's range");
        check(!accept("ext_reset:4294967308,", true, 12), "sender ID that would wrap around to the sender");
        check(!accept("ext_resetX:12,", true, 12) && !accept("xext_reset:12,", true, 12), "only exact command names");
        check(accept("ext_reset:12", true, 12), "a sender ID without a trailing comma is still read");
    }

    // Missing parameters read as empty text instead of null.
    {
        const CTextMessage message = parse("updateSpeakingData:");
        check(message.getProcedureName() != nullptr && std::string(message.getProcedureName()) == "updateSpeakingData",
            "procedure without parameters parses");
        check(message.getParameterCount() == 0, "no parameters");
        check(message.getParameter(0) == nullptr, "missing parameter is null");
        check(message.getParameterAsString(0).empty(), "missing parameter as text is empty");
        check(message.getParameterAsString(1000).empty(), "parameter far past the end as text is empty");
    }
    {
        const CTextMessage message = parse("setTs3ChannelDetails:Ops,<null>,Server,");
        check(message.getParameterAsString(0) == "Ops", "first parameter");
        check(message.getParameterAsString(1).empty(), "<null> parameter is empty");
        check(message.getParameterAsString(2) == "Server", "third parameter");
        check(message.getParameterAsString(3).empty(), "parameter past the end is empty");
    }
    {
        const CTextMessage message = parse("x\xC3\xA9:1,");
        check(message.getProcedureName() == nullptr && message.getParameterAsString(0).empty(),
            "non-ASCII message is rejected without parameters");
    }

    // Text the game sends as character codes (channel name and password).
    {
        const auto decodes = [](const char *const codes, const std::string &expected) {
            std::string text = "unchanged";
            return tre::decodeCharacterCodes(codes, text) && text == expected;
        };
        const auto rejects = [](const char *const codes) {
            std::string text = "unchanged";
            return !tre::decodeCharacterCodes(codes, text) && text == "unchanged";
        };
        check(decodes("", ""), "no codes are empty text");
        check(decodes("79 112 115", "Ops"), "plain letters");
        check(decodes("97 44 98 58 32 37", "a,b: %"), "comma, colon, space and percent sign");
        check(decodes("225 369", "\xC3\xA1\xC5\xB1"), "accented letters");
        check(decodes("1054 8364", "\xD0\x9E\xE2\x82\xAC"), "Cyrillic letter and euro sign");
        check(decodes("128251", "\xF0\x9F\x93\xBB") && decodes("55357 56571", "\xF0\x9F\x93\xBB"),
            "character above U+FFFF as one code or as a surrogate pair");
        check(rejects("Ops") && rejects("79,112") && rejects("-79"), "text that is not codes is rejected");
        check(rejects(" 79") && rejects("79 ") && rejects("79  112"), "missing codes are rejected");
        check(rejects("0") && rejects("1114112") && rejects("4294967375"), "codes out of range are rejected");
        check(rejects("55357") && rejects("56571") && rejects("55357 79") && rejects("55357 55357"),
            "half a surrogate pair is rejected");

        // The other way: names from TeamSpeak for the game
        check(tre::encodeCharacterCodes("").empty() && tre::encodeCharacterCodes("a,b: 1") == "97 44 98 58 32 49", "plain name to codes");
        check(tre::encodeCharacterCodes("\xC3\xA1\xD0\x9E\xE2\x82\xAC\xF0\x9F\x93\xBB") == "225 1054 8364 55357 56571", "letters of every length to codes");
        check(tre::encodeCharacterCodes("a\xFF" "b\xC3") == "97 63 98 63" && tre::encodeCharacterCodes("\xC0\xAF") == "63 63"
            && tre::encodeCharacterCodes("\xED\xA0\x80") == "63 63 63", "bytes that are not UTF-8 become question marks");
        const std::string name = "Hadm\xC5\xB1velet, \xF0\x9F\x93\xBB \xD0\x9E";
        check(decodes(tre::encodeCharacterCodes(name).c_str(), name), "a name survives both ways");
    }

    // Numbered talker state
    {
        using namespace tre::talker;
        Table table;
        std::uint32_t id = 0;
        check(table.accept(2, 81, 1, true, 0), "first state of a talker");
        check(table.accept(2, 81, 1, true, 2000), "a repeat is applied again");
        check(table.accept(2, 81, 2, false, 2100), "the stop is newer than the start");
        check(!table.accept(2, 81, 1, true, 2200), "a start that comes after its own stop is ignored");
        check(!table.takeExpired(100000, id), "who stopped does not expire");
        check(table.accept(2, 81, 3, true, 2300), "the next transmission");
        check(!table.accept(2, 81, 2, false, 2400), "a late stop does not end the next transmission");
        check(table.accept(2, 82, 1, true, 2500), "a restarted plugin counts from the beginning again");
        check(table.accept(3, 81, 1, true, 2500), "talkers are independent");
        check(table.accept(3, 0, 0, false, 2600) && table.accept(3, 0, 0, true, 2700), "an older plugin is always applied");
        check(!table.takeExpired(2500 + kExpireMs, id), "a talker is kept until the time is up");
        check(table.takeExpired(2501 + kExpireMs, id) && id == 2, "a talker without repeats expires");
        check(!table.takeExpired(1000000, id), "expires only once, and older plugins never do");
        check(table.accept(2, 82, 1, true, 1000000), "a repeat after that brings the talker back");
        table.clear();
        check(table.accept(2, 82, 0, true, 0), "nothing is known on another server");

        Sender sender;
        sender.begin(0x80000000U);
        check(sender.session() > 0, "the session is never 0 or negative");
        sender.change(true, 1000);
        const std::int32_t first = sender.number();
        check(!sender.repeat(999 + kRepeatMs) && sender.repeat(1000 + kRepeatMs) && !sender.repeat(1001 + kRepeatMs), "repeats at the interval");
        check(sender.number() == first, "a repeat keeps its number");
        sender.change(true, 5000);
        check(sender.number() == first + 1 && !sender.repeat(5001), "a change counts on and restarts the interval");
        sender.change(false, 6000);
        check(!sender.speaking() && sender.repeat(6000 + kRepeatMs) && !sender.repeat(60000), "a stop is repeated once");
    }

    // A minute of random talking over a link that loses, delays and reorders messages. Counted: how long the listener is
    // wrong about the talker at a time. Without repeats that can last for the whole transmission.
    {
        using namespace tre::talker;
        struct Message { std::int64_t due; std::int32_t number; bool speaking; };
        const auto longestError = [](const bool numbered, const unsigned seed) {
            std::mt19937 random(seed);
            const auto below = [&random](const unsigned n) { return static_cast<std::int64_t>(random() % n); };
            Sender sender;
            sender.begin(seed);
            Table table;
            std::vector<Message> link;
            bool speaking = false, heard = false;
            std::int64_t next = 0, wrongSince = -1, longest = 0;
            for (std::int64_t now = 0; now < 60000; now += 10) {
                const bool change = now >= next;
                if (change) {
                    speaking = !speaking;
                    next = now + 200 + below(15000);
                    sender.change(speaking, now);
                }
                if (change || (numbered && sender.repeat(now))) {
                    if (below(100) >= 30) { // 30 % lost
                        link.push_back({now + 20 + below(300), sender.number(), speaking});
                    }
                }
                for (auto it = link.begin(); it != link.end();) {
                    if (it->due > now) {
                        ++it;
                        continue;
                    }
                    if (!numbered || table.accept(2, sender.session(), it->number, it->speaking, now)) {
                        heard = it->speaking;
                    }
                    it = link.erase(it);
                }
                std::uint32_t id = 0;
                if (numbered && table.takeExpired(now, id)) {
                    heard = false;
                }
                if (heard == speaking) {
                    wrongSince = -1;
                } else if (wrongSince < 0) {
                    wrongSince = now;
                } else {
                    longest = (std::max)(longest, now - wrongSince);
                }
            }
            return longest;
        };
        double before = 0, after = 0;
        constexpr unsigned runs = 500;
        for (unsigned seed = 1; seed <= runs; ++seed) {
            before += static_cast<double>(longestError(false, seed)) / runs;
            after += static_cast<double>(longestError(true, seed)) / runs;
        }
        std::printf("       30 %% of messages lost: longest error per minute %.1f s on average without numbers, %.1f s with\n",
            before / 1000, after / 1000);
        check(after < before / 2, "numbered and repeated state recovers from lost messages");
    }

    std::printf("\n%d of %d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
