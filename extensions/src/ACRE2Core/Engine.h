#pragma once

#include "Singleton.h"
#include "SoundEngine.h"
#include "RpcEngine.h"
#include "Player.h"
#include "IServer.h"
#include "IClient.h"
#include "Self.h"
//#include "KeyHandlerEngine.h"
#include "SoundPlayback.h"
#include "TalkerState.h"

#include "Log.h"


class CEngine : public TSingleton<CEngine>, public CLockable {
public:
    CEngine(void) { g_Log = nullptr; };
    ~CEngine(void) { LOG("* Destroying logging engine."); delete g_Log; };

    

    acre::Result initialize(IClient * client, IServer * externalServer, std::string fromPipeName, std::string toPipeName);
    acre::Result initialize(IClient * client, IServer * externalServer, std::string fromPipeName, std::string toPipeName, std::string loggingPath);

    acre::Result start(const acre::id_t id);
    acre::Result stop();

    acre::Result localStartSpeaking(const acre::Speaking speakingType);
    acre::Result localStartSpeaking(const acre::Speaking speakingType, const std::string radioId);
    acre::Result localStopSpeaking( void );
    // Tells the other players again who speaks and how, after a change during a transmission (unit, voice level).
    // Does nothing while not speaking.
    void localSpeakingChanged();
    // Called regularly while the game is connected: repeats the own state to the other players, and ends the transmissions of
    // talkers whose repeats stay away (TalkerState.h)
    void updateTalkers();

    // False for a message that is older than what is already known about its sender. Session 0: not numbered.
    bool acceptTalkerState(const acre::id_t remoteId, const int32_t session, const int32_t number, const bool speaking);

    acre::Result remoteStartSpeaking(const acre::id_t remoteId, const int32_t languageId, const std::string netId, const acre::Speaking speakingType, const std::string radioId, const acre::volume_t curveScale, const bool backgroundBand = false);
    acre::Result remoteStopSpeaking(const acre::id_t remoteId);
    // Drops every remote transmission. Used when the game or the server goes away: peer commands are ignored while
    // the game is disconnected, so their stops would otherwise never arrive.
    void clearRemoteSpeakers();
    // Radio background: during a transmission with the background band, checks again whether the channel can still
    // take it (someone joined or left, metadata or codec changed) and silences or resumes the game sound.
    void recheckRadioBackground();

    std::map<acre::id_t, CPlayer *> speakingList;

    DECLARE_MEMBER(CSoundEngine *, SoundEngine);
    DECLARE_MEMBER(CRpcEngine *, RpcEngine);
    DECLARE_MEMBER(IServer *, ExternalServer);
    DECLARE_MEMBER(IServer *, GameServer);
    //DECLARE_MEMBER(CKeyHandlerEngine *, KeyHandlerEngine);
    DECLARE_MEMBER(CSoundPlayback *, SoundPlayback);

    DECLARE_MEMBER(BOOL, SoundSystemOverride);

    DECLARE_MEMBER(acre::State, State);
    
    DECLARE_MEMBER(CSelf *, Self);

    DECLARE_MEMBER(IClient *, Client);

private:
    // The caller holds the lock of Self
    void sendStartSpeaking();
    void sendStopSpeaking();

    tre::talker::Sender m_ownState; // guarded by the lock of Self
    tre::talker::Table m_talkers;
};

// True when a plugin command from another TeamSpeak client (TeamSpeak ID remoteId) names our own unit (netId): only
// our own plugin speaks for it, anyone else would take over our identity in the game
inline bool isOwnUnitClaimedByOther(const acre::id_t remoteId, const std::string &netId) {
    CSelf *const self = CEngine::getInstance()->getSelf();
    if (self == nullptr) {
        return false;
    }
    self->lock();
    const bool claimed = remoteId != self->getId() && !self->getNetId().empty() && netId == self->getNetId();
    self->unlock();
    return claimed;
}
