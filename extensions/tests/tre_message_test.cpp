// Checks how the TeamSpeak plugin treats messages it did not create itself:
//  - which plugin commands from other TeamSpeak clients it accepts (ACRE2Shared/RemoteCommand.h),
//  - that missing or malformed parameters read as empty values instead of null (CTextMessage, IMessage).

#include "RemoteCommand.h"
#include "TextMessage.h"

#include <cstdio>
#include <string>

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

    std::printf("\n%d of %d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
