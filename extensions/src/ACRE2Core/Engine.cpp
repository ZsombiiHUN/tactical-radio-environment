#include "Engine.h"
#include "NamedPipeServer.h"
#include "AcreSettings.h"

#include "getClientID.h"
#include "setVoiceCurveModel.h"
#include "updateSpeakingData.h"
#include "ext_remoteStartSpeaking.h"
#include "ext_remoteStopSpeaking.h"
#include "ext_handleGetClientID.h"
#include "getPluginVersion.h"
#include "localMute.h"
#include "setMuted.h"
#include "startRadioSpeaking.h"
#include "stopRadioSpeaking.h"
#include "startGodModeSpeaking.h"
#include "stopGodModeSpeaking.h"
#include "startIntercomSpeaking.h"
#include "stopIntercomSpeaking.h"
#include "startZeusSpeaking.h"
#include "stopZeusSpeaking.h"
#include "setPTTKeys.h"
#include "loadSound.h"
#include "playSound.h"
#include "setSoundSystemMasterOverride.h"
#include "ext_reset.h"
#include "ping.h"
#include "updateSelf.h"
#include "setSelectableVoiceCurve.h"
#include "setSetting.h"
#include "setTs3ChannelDetails.h"
#include "getVOIPServerName.h"
#include "getVOIPChannelName.h"
#include "getVOIPChannelUID.h"
#include "getVOIPServerUID.h"
#include "setRadioNoise.h"
#include "setRadioBackground.h"
#include <shlobj.h>

#include <chrono>
#include <random>

namespace {
    int64_t steadyMs() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
}

acre::Result CEngine::initialize(IClient *client, IServer *externalServer, std::string fromPipeName, std::string toPipeName) {

    if (!g_Log) {
#ifdef ACRE_PIPE_SUFFIX
        std::string acrePluginLog{"tre_plugin" ACRE_PIPE_SUFFIX ".log"}; // test build, keep the real log untouched
#else
        std::string acrePluginLog{"tre_plugin.log"};
#endif
        std::array<char, MAX_PATH> appDataPath{""};
#ifdef ACRE_PIPE_SUFFIX
        // Match the test runners' LOCALAPPDATA so they can isolate logs in a writable directory.
        const DWORD length = GetEnvironmentVariableA("LOCALAPPDATA", appDataPath.data(), MAX_PATH);
        if (length > 0 && length < MAX_PATH) {
#else
        if (SUCCEEDED(SHGetFolderPath(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, appDataPath.data()))) {
#endif
            acrePluginLog = std::string(appDataPath.data()) + "\\Arma 3\\" + acrePluginLog;
        }
        g_Log = (Log *) new Log(acrePluginLog.c_str());
        LOG("* Logging engine initialized.");
    }
    LOG("Configuration Path: {%s\\tre.ini}", client->getConfigFilePath().c_str());
    CAcreSettings::getInstance()->load(client->getConfigFilePath() + "\\tre.ini");

    this->setClient(client);
    this->setExternalServer(externalServer);

    this->m_GameServer = new CNamedPipeServer(fromPipeName, toPipeName);
    this->m_SoundEngine = new CSoundEngine();
    this->m_RpcEngine = new CRpcEngine();
    //this->m_KeyHandlerEngine = new CKeyHandlerEngine();
    this->m_SoundPlayback = new CSoundPlayback();
    this->setSoundSystemOverride(false);

    this->setSelf(new CSelf());

    this->getRpcEngine()->addProcedure(new getClientID());
    this->getRpcEngine()->addProcedure(new setVoiceCurveModel());
    this->getRpcEngine()->addProcedure(new updateSpeakingData());
    this->getRpcEngine()->addProcedure(new ext_remoteStartSpeaking());
    this->getRpcEngine()->addProcedure(new ext_remoteStopSpeaking());
    this->getRpcEngine()->addProcedure(new ext_handleGetClientID());
    this->getRpcEngine()->addProcedure(new getPluginVersion());
    this->getRpcEngine()->addProcedure(new localMute());
    this->getRpcEngine()->addProcedure(new setMuted());
    this->getRpcEngine()->addProcedure(new startRadioSpeaking());
    this->getRpcEngine()->addProcedure(new stopRadioSpeaking());
    this->getRpcEngine()->addProcedure(new startGodModeSpeaking());
    this->getRpcEngine()->addProcedure(new stopGodModeSpeaking());
    this->getRpcEngine()->addProcedure(new startIntercomSpeaking());
    this->getRpcEngine()->addProcedure(new stopIntercomSpeaking());
    this->getRpcEngine()->addProcedure(new startZeusSpeaking());
    this->getRpcEngine()->addProcedure(new stopZeusSpeaking());
    this->getRpcEngine()->addProcedure(new setPTTKeys());
    this->getRpcEngine()->addProcedure(new loadSound());
    this->getRpcEngine()->addProcedure(new playLoadedSound());
    this->getRpcEngine()->addProcedure(new setSoundSystemMasterOverride());
    this->getRpcEngine()->addProcedure(new ext_reset());
    this->getRpcEngine()->addProcedure(new ping());
    this->getRpcEngine()->addProcedure(new updateSelf());
    this->getRpcEngine()->addProcedure(new setSelectableVoiceCurve());
    this->getRpcEngine()->addProcedure(new setSetting());
    this->getRpcEngine()->addProcedure(new setTs3ChannelDetails());
    this->getRpcEngine()->addProcedure(new getVOIPServerName());
    this->getRpcEngine()->addProcedure(new getVOIPChannelName());
    this->getRpcEngine()->addProcedure(new getVOIPChannelUID());
    this->getRpcEngine()->addProcedure(new getVOIPServerUID());
    this->getRpcEngine()->addProcedure(new setRadioNoise());
    this->getRpcEngine()->addProcedure(new setRadioBackground());

    // Initialize the client, because it never was derp
    this->getClient()->initialize();

    return acre::Result::ok;
}

acre::Result CEngine::initialize(IClient *client, IServer *externalServer, std::string fromPipeName, std::string toPipeName, std::string loggingPath) {

    g_Log = (Log *)new Log(const_cast<char *>(loggingPath.c_str()));
    LOG("* Logging engine initialized.");

    return initialize(client, externalServer, fromPipeName, toPipeName);
}

acre::Result CEngine::start(const acre::id_t id) {
    this->getSelf()->lock();
    this->m_ownState.begin(std::random_device{}());
    this->getSelf()->unlock();

    if (this->getExternalServer()) {
        this->getExternalServer()->initialize();
    } else {
        return acre::Result::error;
    }

    if (this->getGameServer()) {
        this->getGameServer()->initialize();
    } else {
        return acre::Result::error;
    }
    /*
    if (this->getKeyHandlerEngine()) {
        this->getKeyHandlerEngine()->initialize();
    } else {
        return acre::Result::error;
    }
    */
    this->getClient()->unMuteAll();
    this->setState(acre::State::running);
    return acre::Result::ok;
}

acre::Result CEngine::stop() {
    LOG("Engine Shutting Down");
    this->setState(acre::State::stopping);

    if (this->getRpcEngine()) {
        this->getRpcEngine()->stopWorker();
    }

    if (this->getGameServer()) {
        this->getGameServer()->shutdown();
    }

    if (this->getClient()) {
        this->getClient()->releaseGameInput();
        this->getClient()->unMuteAll();
    }

    if (this->getExternalServer()) {
        this->getExternalServer()->shutdown();
    }

    // A replacement server can assign the same client IDs to unrelated speakers.
    this->clearRemoteSpeakers();
    this->m_talkers.clear();

    // The game pipe and the RPC worker are stopped: release the radio background capture (thread and handles)
    if (this->getSoundEngine()) {
        this->getSoundEngine()->shutdownCapture();
    }

    CAcreSettings::getInstance()->save();

    this->setState(acre::State::stopped);
    LOG("Engine Shutdown Complete");
    return acre::Result::ok;
}

acre::Result CEngine::localStartSpeaking(const acre::Speaking speakingType) {
    this->localStartSpeaking(speakingType, "");
    return acre::Result::ok;
}

acre::Result CEngine::localStartSpeaking(const acre::Speaking speakingType, const std::string radioId) {
    // send a start speaking event to everyone
    TRACE("Local START speaking: %d, %s", speakingType, radioId.c_str());
    this->getSelf()->lock();
    this->getSoundEngine()->monitoring = speakingType == acre::Speaking::radio;
    this->getSelf()->setCurrentRadioId(radioId);
    this->getSelf()->setSpeakingType(speakingType);
    this->getSelf()->clearSoundChannels();

    // Radio background (RadioBackground.h): on the radio, the game's sound goes out above the voice when it is
    // captured and every listener's plugin can take it apart again (checked by the client: TeamSpeak codec, versions)
    bool backgroundBand = false;
    if (speakingType == acre::Speaking::radio) {
        // One line per radio transmission in the plugin log, so a missing background can be explained
        std::string why;
        if (!this->getSoundEngine()->radioBackgroundEnabled()) {
            why = "off in the settings, or no word from the game yet";
        } else if (!this->getSoundEngine()->radioBackgroundReady()) {
            why = "the game's sound is not being captured (see the capture lines above)";
        } else if (this->getClient() == nullptr || !this->getClient()->radioBackgroundAllowed(&why)) {
            if (why.empty()) {
                why = "not allowed by the voice client";
            }
        } else {
            backgroundBand = true;
        }
        if (backgroundBand) {
            LOG("Radio transmission: battlefield sound on");
        } else {
            LOG("Radio transmission: battlefield sound not sent: %s", why.c_str());
        }
    }
    this->getSoundEngine()->setBackgroundBand(backgroundBand);

    this->getSelf()->setSpeaking(true);
    this->m_ownState.change(true, steadyMs());
    this->sendStartSpeaking();

    // Send the local start speaking event to ourselves, so we can play squawk, etc in game.
    CEngine::getInstance()->getGameServer()->sendMessage( CTextMessage::formatNewMessage("localStartSpeaking",
        "%d,%d,%d,%s,",
        this->getSelf()->getId(),
        this->getSelf()->getCurrentLanguageId(),
        this->getSelf()->getSpeakingType(),
        this->getSelf()->getCurrentRadioId().c_str()
        )
    );

    this->getSelf()->unlock();
    return acre::Result::ok;
}

void CEngine::sendStartSpeaking() {
    CSelf *const self = this->getSelf();
    // Parameter 6 (background band) is read by TRE 1.1+; older plugins ignore it, but are never sent the band.
    // Without it listeners would stop taking the band apart for the rest of the transmission.
    // Parameters 7 and 8 (session and number, TalkerState.h) are ignored by plugins that do not know them.
    this->getExternalServer()->sendMessage(
        CTextMessage::formatNewMessage("ext_remoteStartSpeaking",
            "%d,%d,%s,%d,%s,%f,%d,%d,%d,",
            self->getId(),
            self->getCurrentLanguageId(),
            self->getNetId().c_str(),
            self->getSpeakingType(),
            self->getCurrentRadioId().c_str(),
            self->getSelectableCurveScale(),
            this->getSoundEngine()->getBackgroundBand() ? 1 : 0,
            this->m_ownState.session(),
            this->m_ownState.number()
        )
    );
}

void CEngine::sendStopSpeaking() {
    this->getExternalServer()->sendMessage(
        CTextMessage::formatNewMessage("ext_remoteStopSpeaking",
            "%d,%s,%d,%d,",
            this->getSelf()->getId(),
            this->getSelf()->getNetId().c_str(),
            this->m_ownState.session(),
            this->m_ownState.number()
        )
    );
}

void CEngine::localSpeakingChanged() {
    this->getSelf()->lock();
    if (this->getSelf()->getSpeaking()) {
        this->m_ownState.change(true, steadyMs());
        this->sendStartSpeaking();
    }
    this->getSelf()->unlock();
}

void CEngine::updateTalkers() {
    if (this->getState() != acre::State::running) {
        return;
    }
    const int64_t now = steadyMs();
    this->getSelf()->lock();
    if (this->m_ownState.repeat(now)) {
        if (this->m_ownState.speaking()) {
            this->sendStartSpeaking();
        } else {
            this->sendStopSpeaking();
        }
    }
    this->getSelf()->unlock();

    uint32_t expired = 0;
    while (this->m_talkers.takeExpired(now, expired)) {
        LOG("No word from client %u for %d seconds, ending their transmission", expired, static_cast<int32_t>(tre::talker::kExpireMs / 1000));
        // The RPC worker serializes starts and stops
        this->getRpcEngine()->runProcedure(this->getExternalServer(), CTextMessage::formatNewMessage("ext_reset", "%u,", expired));
    }
}

bool CEngine::acceptTalkerState(const acre::id_t remoteId, const int32_t session, const int32_t number, const bool speaking) {
    return this->m_talkers.accept(static_cast<uint32_t>(remoteId), session, number, speaking, steadyMs());
}

void CEngine::recheckRadioBackground() {
    CSoundEngine *const soundEngine = this->getSoundEngine();
    if (soundEngine == nullptr || !soundEngine->getBackgroundBand()) {
        return;
    }
    // Listeners were told at the start that the band is there, so it stays (no restart); only its content changes
    std::string why;
    const bool allowed = (this->getClient() != nullptr) && this->getClient()->radioBackgroundAllowed(&why);
    if (soundEngine->setBackgroundSuppressed(!allowed)) {
        if (allowed) {
            LOG("Radio background: game sound resumed for the rest of this transmission");
        } else {
            LOG("Radio background: game sound paused for the rest of this transmission: %s", why.c_str());
        }
    }
}

acre::Result CEngine::localStopSpeaking( void ) {
    this->getSoundEngine()->monitoring = false;
    // Locked until the stop is on its way: a repeat of the start from updateTalkers() must not come after it
    this->getSelf()->lock();
    this->getSelf()->setSpeaking(false);
    if (this->getSoundEngine()->getBackgroundBand()) {
        this->getSoundEngine()->setBackgroundBand(false);
        // What went out: "gate open" is the share of time the game allowed it, "sound" the share with game sound
        // in it (silence in a quiet spot is normal), and what paused it
        const CSoundEngine::BackgroundReport report = this->getSoundEngine()->takeBackgroundReport();
        LOG("Radio transmission ended: %.1f s, battlefield sound allowed %d%%, sounding %d%%, peak %.0f dBFS, rms %.0f dBFS, voice %.0f dBFS, headset %s, paused by: %s",
            report.seconds, report.openPercent, report.soundPercent, report.peakDb, report.rmsDb, report.voiceDb,
            report.headset ? "yes" : "no", report.pausedBy.empty() ? "nothing" : report.pausedBy.c_str());
    } else {
        this->getSoundEngine()->setBackgroundBand(false);
    }
    this->m_ownState.change(false, steadyMs());
    this->sendStopSpeaking();
    this->getSelf()->unlock();

    CEngine::getInstance()->getGameServer()->sendMessage( CTextMessage::formatNewMessage("localStopSpeaking",
        "%d,%d,%s,",
        this->getSelf()->getId(),
        this->getSelf()->getSpeakingType(),
        this->getSelf()->getCurrentRadioId().c_str()
        )
    );

    return acre::Result::ok;
}

acre::Result CEngine::remoteStartSpeaking(const acre::id_t remoteId, const int32_t languageId, const std::string netId, const acre::Speaking speakingType, const std::string radioId, const acre::volume_t curveScale, const bool backgroundBand) {
    TRACE("Remote Start Speaking Enter: %d, %d", remoteId, speakingType);
    // The TeamSpeak audio thread reads speakingList under the mixer lock (CSoundEngine::onEditPlaybackVoiceDataEvent)
    CSoundMixer *const mixer = this->getSoundEngine()->getSoundMixer();
    mixer->lock();
    auto it = this->speakingList.find(remoteId);
    // Curve and background updates repeat the start RPC. Only reuse the same transmission.
    if (it != this->speakingList.end() && it->second->getNetId() == netId &&
        it->second->getCurrentRadioId() == radioId && it->second->getTransmissionType() == speakingType &&
        it->second->getTransmissionLanguage() == languageId) {
        it->second->setSelectableCurveScale(curveScale);
        const bool hadBand = it->second->getBackgroundBand();
        it->second->setBackgroundBand(backgroundBand);
        mixer->unlock();
        if (hadBand != backgroundBand) {
            LOG("Radio from client %d: battlefield sound %s during the transmission", remoteId, backgroundBand ? "started" : "stopped");
        }
        return acre::Result::ok;
    }
    if (it != this->speakingList.end()) {
        // The RPC worker serializes starts and stops. Release the mixer before destroying channels.
        mixer->unlock();
        remoteStopSpeaking(remoteId);
        mixer->lock();
    }
    CPlayer *remotePlayer = new CPlayer(remoteId);
    remotePlayer->setTransmissionLanguage(languageId);
    remotePlayer->setTransmissionType(speakingType);
    remotePlayer->setSpeakingType(speakingType);
    remotePlayer->setSelectableCurveScale(curveScale);
    remotePlayer->setBackgroundBand(backgroundBand);
    remotePlayer->setCurrentRadioId(radioId);
    remotePlayer->setNetId(netId);
    this->speakingList.insert(std::pair<acre::id_t, CPlayer *>(remoteId, remotePlayer));
    mixer->unlock();
    if (speakingType == acre::Speaking::radio) {
        LOG("Radio from client %d: battlefield sound %s", remoteId, backgroundBand ? "on" : "not sent by the talker (their plugin log says why)");
    }

    CEngine::getInstance()->getGameServer()->sendMessage( CTextMessage::formatNewMessage("remoteStartSpeaking",
        "%d,%d,%s,%d,%s,",
        remoteId,
        languageId,
        netId.c_str(),
        speakingType,
        radioId.c_str()
        )
    );

    return acre::Result::ok;
}

void CEngine::clearRemoteSpeakers() {
    if (!this->getSoundEngine()) {
        return;
    }
    // Taken out under the mixer lock, deleted after it: the audio thread only reaches players through speakingList
    CSoundMixer *const mixer = this->getSoundEngine()->getSoundMixer();
    decltype(speakingList) retired;
    mixer->lock();
    retired.swap(speakingList);
    mixer->unlock();
    for (const auto &entry : retired) {
        delete entry.second;
    }
}

acre::Result CEngine::remoteStopSpeaking(const acre::id_t remoteId) {
    TRACE("Remote STOP Speaking Enter: %d", remoteId);
    // Taken out of speakingList under the mixer lock: once it is released the TeamSpeak audio thread can no longer be
    // using the player, so it can be deleted (see remoteStartSpeaking)
    CPlayer *remotePlayer = nullptr;
    CSoundMixer *const mixer = this->getSoundEngine()->getSoundMixer();
    mixer->lock();
    auto it = this->speakingList.find(remoteId);
    if (it != this->speakingList.end()) {
        remotePlayer = (CPlayer *)it->second;
        this->speakingList.erase(it);
    }
    mixer->unlock();
    if (remotePlayer != nullptr) {
        if (remotePlayer->getBackgroundBand()) {
            // Silence here while the talker's log shows sound going out means the band was lost on the way
            LOG("Radio from client %d ended: battlefield sound received over %.1f s, peak %.0f dBFS, rms %.0f dBFS", remotePlayer->getId(),
                static_cast<float>(remotePlayer->backgroundMeter.frames()) / 48000.0f, remotePlayer->backgroundMeter.peakDb(),
                remotePlayer->backgroundMeter.rmsDb());
        }

        CEngine::getInstance()->getGameServer()->sendMessage( CTextMessage::formatNewMessage("remoteStopSpeaking",
            "%d,%s,%d,%s,",
            remotePlayer->getId(),
            remotePlayer->getNetId().c_str(),
            remotePlayer->getTransmissionType(),
            remotePlayer->getCurrentRadioId().c_str()
            )
        );

        delete remotePlayer;
    }
    return acre::Result::ok;
}
