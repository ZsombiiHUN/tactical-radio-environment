// The functions Manpack calls (inc/manpack_plugin.h)

#include "compat.h"

#include "Engine.h"
#include "Log.h"
#include "SoundEngine.h"
#include "TextMessage.h"

#include "ManpackClient.h"
#include "ManpackServer.h"
#include "PipeNames.h"

const ManpackHost *manpack = nullptr;

namespace {
    CManpackClient *client = nullptr;
    CManpackServer *server = nullptr;

    // Ends what the game still hears from this client. Queued behind the client's own commands on the RPC worker, so a
    // start that is still waiting there cannot bring the transmission back.
    void endTransmission(const ManpackClientId id) {
        CEngine *const engine = CEngine::getInstance();
        if (engine->getRpcEngine() != nullptr && engine->getGameServer()->getConnected()) {
            engine->getRpcEngine()->runProcedure(server, CTextMessage::formatNewMessage("ext_reset", "%u,", id));
        }
    }

    bool hearsGame() {
        CEngine *const engine = CEngine::getInstance();
        return !engine->getSoundSystemOverride() && engine->getGameServer() != nullptr && engine->getGameServer()->getConnected();
    }

    int32_t MANPACK_CALL init() {
        client = new CManpackClient();
        server = new CManpackServer();
        return CEngine::getInstance()->initialize(client, server, FROM_PIPENAME, TO_PIPENAME) == acre::Result::ok ? 1 : 0;
    }

    void MANPACK_CALL onDisconnected() {
        client->stop();
    }

    void MANPACK_CALL shutdown() {
        client->stop();
    }

    void MANPACK_CALL onConnected(const ManpackClientId ownClient) {
        CEngine::getInstance()->getSelf()->setId(ownClient);
        client->start(ownClient);
    }

    void MANPACK_CALL onClientJoined(ManpackClientId) {
        CEngine::getInstance()->recheckRadioBackground();
    }

    void MANPACK_CALL onClientLeft(const ManpackClientId id) {
        endTransmission(id);
        CEngine::getInstance()->recheckRadioBackground();
    }

    // TRE's messages only reach the talker's own channel, so whoever is no longer in ours cannot tell us that they stopped
    void MANPACK_CALL onClientMoved(const ManpackClientId id, const ManpackChannelId from, const ManpackChannelId to) {
        const ManpackClientId own = manpack->get_own_client(manpack);
        if (id != own) {
            if (static_cast<int32_t>(to) != manpack->get_client_int(manpack, own, MANPACK_CLIENT_CHANNEL)) {
                endTransmission(id);
            }
        } else if (from != to) {
            for (const ManpackClientId other : CManpackClient::clients()) {
                if (other != own && static_cast<int32_t>(to) != manpack->get_client_int(manpack, other, MANPACK_CLIENT_CHANNEL)) {
                    endTransmission(other);
                }
            }
        }
        CEngine::getInstance()->recheckRadioBackground();
    }

    void MANPACK_CALL onTalking(const ManpackClientId id, int32_t) {
        if (id == manpack->get_own_client(manpack)) {
            client->updateDirectSpeech();
        }
    }

    // A listener's plugin starts, stops or is replaced by an older one (radio background)
    void MANPACK_CALL onClientData(ManpackClientId) {
        CEngine::getInstance()->recheckRadioBackground();
    }

    void MANPACK_CALL onMessage(const ManpackClientId from, const void *const data, const size_t length) {
        if (CEngine::getInstance()->getGameServer()->getConnected()) {
            server->handleMessage(from, data, length);
        }
    }

    void MANPACK_CALL onMicAudio(int16_t *const samples, const size_t frames, int32_t *const transmit) {
        // The radio engine changes the samples in place; the flags TeamSpeak wants are not needed here
        int edited = *transmit ? 2 : 0;
        CEngine::getInstance()->getSoundEngine()->onEditCapturedVoiceDataEvent(samples, static_cast<int>(frames), 1, &edited);
    }

    void MANPACK_CALL onVoiceAudio(const ManpackClientId id, int16_t *const samples, const size_t frames, const uint32_t channels) {
        if (hearsGame()) {
            CEngine::getInstance()->getSoundEngine()->onEditPlaybackVoiceDataEvent(id, samples, static_cast<int>(frames),
                static_cast<int>(channels));
        }
    }

    void MANPACK_CALL onMixAudio(int16_t *const samples, const size_t frames, const uint32_t channels, const uint32_t speakerMask) {
        if (hearsGame()) {
            CEngine::getInstance()->getSoundEngine()->onEditMixedPlaybackVoiceDataEvent(samples, static_cast<int>(frames),
                static_cast<int>(channels), speakerMask);
        }
    }

    const ManpackPlugin plugin = {
        sizeof(ManpackPlugin),
        MANPACK_API_VERSION,
        "tre",
        ACRE_NAME,
        ACRE_VERSION,
        ACRE_TEAM,
        1, // voices in mono: the radio engine places them itself
        init,
        shutdown,
        onConnected,
        onDisconnected,
        onClientJoined,
        onClientLeft,
        onClientMoved,
        onTalking,
        onClientData,
        onMessage,
        onMicAudio,
        onVoiceAudio,
        onMixAudio,
    };
}

MANPACK_EXPORT const ManpackPlugin *MANPACK_CALL manpack_plugin(const ManpackHost *host) {
    manpack = host;
    return &plugin;
}
