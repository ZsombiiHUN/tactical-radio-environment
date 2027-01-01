#include "compat.h"

#include "TS3Client.h"
#include "Engine.h"
#include "Types.h"
#include "TsFunctions.h"
#include "shlobj.h"
#include "Shlwapi.h"
#include "Log.h"
#include "Utf8Path.h"
#include <thread>
#include <exception>
#include <sstream>
#include <string>
#include <vector>
#include <numeric>

#include "AcreSettings.h"
#include "TrePresence.h"

#pragma comment(lib, "Shlwapi.lib")

#define INVALID_TS3_CHANNEL -1
#define DEFAULT_TS3_CHANNEL "ACRE"

extern TS3Functions ts3Functions;
extern char *pluginID;

//TS3Functions CTS3Client::ts3Functions;

acre::Result CTS3Client::initialize(void) {
    setPreviousTSChannel(INVALID_TS3_CHANNEL);
    setInputActive(false);
    setState(acre::State::stopped);
    return acre::Result::ok;
}

std::string CTS3Client::uniqueIdOf(const uint64 tab_, const anyID id_) {
    char *text = nullptr;
    if (ts3Functions.getClientVariableAsString(tab_, id_, CLIENT_UNIQUE_IDENTIFIER, &text) != ERROR_ok || text == nullptr)
        return std::string();
    const std::string unique_id = text;
    ts3Functions.freeMemory(text);
    return unique_id;
}

acre::Result CTS3Client::requestUnmute(const uint64 tab_, const std::vector<anyID> &clients_) {
    std::vector<anyID> clients;
    std::vector<anyID> refused;
    std::vector<std::string> unique_ids;
    for (const anyID client : clients_) {
        const std::string unique_id = uniqueIdOf(tab_, client);
        int muted = 0;
        if (unique_id.empty() || ts3Functions.getClientVariableAsInt(tab_, client, CLIENT_IS_MUTED, &muted) != ERROR_ok) continue;
        // After a refused unmute TeamSpeak shows the client as unmuted. If it is muted again since, the player did that.
        const bool was_refused = m_refusedUnmutes.count(unique_id) != 0;
        if (was_refused && muted != 0) {
            m_refusedUnmutes.erase(unique_id);
            m_gameMutes.erase(unique_id);
            continue;
        }
        // Otherwise always ask, also when shown as unmuted: right after a mute TeamSpeak may not show it yet
        if (was_refused) refused.push_back(client);
        clients.push_back(client);
        unique_ids.push_back(unique_id);
    }
    if (clients.empty()) return acre::Result::ok;
    if (!refused.empty()) {
        // TeamSpeak ignores an unmute of a client it shows as unmuted, without an answer. Mute it first.
        refused.push_back(0);
        if (ts3Functions.requestMuteClients(tab_, refused.data(), nullptr) != ERROR_ok) return acre::Result::error;
    }
    char code[128] = {};
    if (pluginID != nullptr) ts3Functions.createReturnCode(pluginID, code, sizeof(code));
    clients.push_back(0);
    const bool sent = ts3Functions.requestUnmuteClients(tab_, clients.data(), code[0] ? code : nullptr) == ERROR_ok;
    for (const std::string &unique_id : unique_ids) {
        m_refusedUnmutes.erase(unique_id);
        // Forgotten right away: a mute the player sets from now on is theirs
        if (sent) {
            m_gameMutes.erase(unique_id);
            m_recentUnmutes[unique_id] = std::chrono::steady_clock::now();
        } else {
            m_gameMutes.insert(unique_id);
        }
    }
    if (!sent) return acre::Result::error;
    if (code[0]) m_pendingUnmutes[code] = unique_ids;
    return acre::Result::ok;
}

void CTS3Client::forgetOldUnmutes() {
    const auto now = std::chrono::steady_clock::now();
    for (auto unmute = m_recentUnmutes.begin(); unmute != m_recentUnmutes.end();) {
        if (now - unmute->second > std::chrono::seconds(1)) unmute = m_recentUnmutes.erase(unmute);
        else ++unmute;
    }
}

bool CTS3Client::onServerReply(const std::string &returnCode_, const unsigned int error_) {
    std::lock_guard<std::mutex> lock(m_muteMutex);
    const auto request = m_pendingUnmutes.find(returnCode_);
    if (request == m_pendingUnmutes.end()) return false;
    if (error_ != ERROR_ok) {
        // Refused, usually for flooding: the server still holds the voice back. The game's next list tries again.
        for (const std::string &unique_id : request->second) {
            if (m_gameMutes.count(unique_id) == 0) m_refusedUnmutes.insert(unique_id);
        }
    }
    m_pendingUnmutes.erase(request);
    return true;
}

acre::Result CTS3Client::setMuted(const acre::id_t id_, const bool muted_) {
    std::lock_guard<std::mutex> lock(m_muteMutex);
    const anyID id = static_cast<anyID>(id_);
    if (!id || id != id_) return acre::Result::error;
    const anyID clients[] = {id, 0};
    const uint64 tab = treServer();
    const std::string unique_id = uniqueIdOf(tab, id);
    if (unique_id.empty()) return acre::Result::error;
    if (muted_) {
        if (!CEngine::getInstance()->getGameServer()->getConnected()) return acre::Result::error;
        int alreadyMuted = 0;
        if (ts3Functions.getClientVariableAsInt(tab, id, CLIENT_IS_MUTED, &alreadyMuted) != ERROR_ok)
            return acre::Result::error;
        // Never take ownership of an existing TeamSpeak mute.
        if (alreadyMuted) return acre::Result::ok;
        if (ts3Functions.requestMuteClients(tab, clients, nullptr) != ERROR_ok) return acre::Result::error;
        m_refusedUnmutes.erase(unique_id);
        m_recentUnmutes.erase(unique_id);
        m_gameMutes.insert(unique_id);
    } else if (isGameMute(unique_id)) {
        return requestUnmute(tab, {id});
    }
    return acre::Result::ok;
}

acre::Result CTS3Client::setMuted(std::list<acre::id_t> idList_, bool muted_) {
    for (const auto id : idList_) {
        if (setMuted(id, muted_) != acre::Result::ok) return acre::Result::error;
    }
    return acre::Result::ok;
}

acre::Result CTS3Client::getMuted(acre::id_t id_) {
    std::lock_guard<std::mutex> lock(m_muteMutex);
    return isGameMute(uniqueIdOf(treServer(), static_cast<anyID>(id_))) ? acre::Result::ok : acre::Result::error;
}

acre::Result CTS3Client::stop() {
    if (CEngine::getInstance() != NULL) {
        {
            std::lock_guard<std::mutex> lock(m_muteMutex);
            forgetOldUnmutes();
        }
        CEngine::getInstance()->stop();
        this->setState(acre::State::stopping);
        if (this->m_versionThreadHandle.joinable()) {
            this->m_versionThreadHandle.join();
        }
        this->setState(acre::State::stopped);

    }
    return acre::Result::ok;
}

acre::Result CTS3Client::start(const acre::id_t id_) {
    setPreviousTSChannel(INVALID_TS3_CHANNEL);
    this->setInputActive(false);
    this->setDirectFirst(false);
    this->setMainPTTDown(false);
    this->setRadioPTTDown(false);
    this->setIntercomPTTDown(false);
    this->setGodPTTDown(false);
    this->setZeusPTTDown(false);
    this->setHitTSSpeakingEvent(false);
    this->setOnRadio(false);
    this->setTsSpeakingState(STATUS_NOT_TALKING);
    {
        std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
        // A lost connection cannot be told to lift the game's microphone mute (releaseGameInput). Back on the same tab,
        // lift it now if TeamSpeak kept it; the game mutes again if the player still may not talk.
        if (m_mutedInputTab != id_) m_mutedInput = false;
        enableMicrophone(true);
    }
    {
        // New connection: the server only holds back whom TeamSpeak shows as muted, so a refused unmute is done now.
        // When the connection ended right after an unmute, TeamSpeak may bring the mute back, even a confirmed one: whoever
        // is not shown as unmuted now is still muted for the game.
        std::lock_guard<std::mutex> lock(m_muteMutex);
        m_pendingUnmutes.clear();
        m_refusedUnmutes.clear();
        if (!m_recentUnmutes.empty()) {
            const uint64 tab = static_cast<uint64>(id_);
            anyID *online = nullptr;
            if (ts3Functions.getClientList(tab, &online) == ERROR_ok && online != nullptr) {
                for (const anyID *client = online; *client != 0; ++client) {
                    int muted = 0;
                    if (ts3Functions.getClientVariableAsInt(tab, *client, CLIENT_IS_MUTED, &muted) == ERROR_ok && muted == 0)
                        m_recentUnmutes.erase(uniqueIdOf(tab, *client));
                }
                ts3Functions.freeMemory(online);
            }
            for (const auto &unmute : m_recentUnmutes) m_gameMutes.insert(unmute.first);
            m_recentUnmutes.clear();
        }
    }
    CEngine::getInstance()->start(id_);
    this->setState(acre::State::running);
    this->setIsX3DInitialized(false);

    this->m_versionThreadHandle = std::thread(&CTS3Client::exPersistVersion, this);

    return acre::Result::ok;
}

acre::Result CTS3Client::exPersistVersion( void ) {

    // Shows other TeamSpeak users that this client has TRE (info panel and channel check, see TrePresence.h).
    CTS3Client::setClientMetadata(tre::presence::buildMetadata(ACRE_VERSION, false, !CAcreSettings::getInstance()->getDisableHrtf()).c_str());

    ts3Functions.printMessageToCurrentTab("TRE loaded and initialized");
    ts3Functions.printMessageToCurrentTab(ACRE_VERSION_METADATA);

    bool warnedAboutAcre = false;
    clock_t run = clock() / CLOCKS_PER_SEC;
    clock_t delta = run;
    while (this->getState() == acre::State::running && CEngine::getInstance()->getExternalServer()) {

        // TeamSpeak may load ACRE2 after TRE. A disabled DLL on disk is harmless.
        if (!warnedAboutAcre && (GetModuleHandleW(L"acre2_win64.dll") || GetModuleHandleW(L"acre2_win32.dll"))) {
            warnedAboutAcre = true;
            ts3Functions.printMessageToCurrentTab("TRE: ACRE2 is also loaded. Disable ACRE2 in Tools > Options > Addons.");
        }
        delta = (clock() / CLOCKS_PER_SEC) - run;
        if (delta > (PERSIST_VERSION_TIMER / 1000) ) {
            const std::string metadata = tre::presence::buildMetadata(ACRE_VERSION, CEngine::getInstance()->getGameServer()->getConnected(),
                !CAcreSettings::getInstance()->getDisableHrtf());
            CTS3Client::setClientMetadata(metadata.c_str());
            run = clock() / CLOCKS_PER_SEC;
        }

        Sleep(100);
    }

    return acre::Result::error;
}

acre::Result CTS3Client::setClientMetadata(const char *const data) {
    char* clientInfo{nullptr};
    anyID myID;
    if (ts3Functions.getClientID(treServer(), &myID) != ERROR_ok) return acre::Result::error;
    if (Ts3ErrorType::ERROR_ok == ts3Functions.getClientVariableAsString(treServer(), myID, CLIENT_META_DATA, &clientInfo)) {
        std::string to_set;
        std::string_view sharedMsg = clientInfo;
        const size_t start_pos = sharedMsg.find(START_DATA);
        const size_t end_pos = sharedMsg.find(END_DATA);
        if ((start_pos == std::string::npos) || (end_pos == std::string::npos)) {
            to_set = to_set + START_DATA + data + END_DATA;
        } else {
            const std::string before = (std::string)sharedMsg.substr(0, start_pos);
            const std::string after = (std::string)sharedMsg.substr(end_pos + strlen(END_DATA), std::string::npos);
            to_set = before + START_DATA + data + END_DATA + after;
        }
        ts3Functions.setClientSelfVariableAsString(treServer(), CLIENT_META_DATA, to_set.c_str());
    }
    ts3Functions.freeMemory(clientInfo);
    ts3Functions.flushClientSelfUpdates(treServer(), NULL);
    return acre::Result::ok;
}

// Radio background (ACRE2Core/RadioBackground.h): the channel's codec must carry the band above the voice, and every
// TRE listener in the channel must be able to take it apart (TrePresence.h), or they would hear it as a hiss.
bool CTS3Client::radioBackgroundAllowed(std::string *reason) {
    const auto refuse = [reason](const std::string &why) {
        if (reason != nullptr) {
            *reason = why;
        }
        return false;
    };
    const uint64 server = treServer();
    anyID myId = 0;
    uint64 channel = 0;
    if (ts3Functions.getClientID(server, &myId) != ERROR_ok || ts3Functions.getChannelOfClient(server, myId, &channel) != ERROR_ok) {
        return refuse("not in a TeamSpeak channel");
    }
    int32_t codec = -1;
    int32_t quality = -1;
    if (ts3Functions.getChannelVariableAsInt(server, channel, CHANNEL_CODEC, &codec) != ERROR_ok
        || ts3Functions.getChannelVariableAsInt(server, channel, CHANNEL_CODEC_QUALITY, &quality) != ERROR_ok) {
        return refuse("cannot read the channel's codec");
    }
    if (!tre::presence::codecCarriesBackground(codec, quality)) {
        return refuse("channel codec " + std::to_string(codec) + " quality " + std::to_string(quality)
            + ", needs Opus Voice 5+ or Opus Music 3+");
    }

    anyID *clients = nullptr;
    if (ts3Functions.getChannelClientList(server, channel, &clients) != ERROR_ok || clients == nullptr) {
        return refuse("cannot list the clients in the channel");
    }
    std::string blocked;
    for (anyID *client = clients; *client != 0; ++client) {
        if (*client == myId) {
            continue;
        }
        char *metaData = nullptr;
        if (ts3Functions.getClientVariableAsString(server, *client, CLIENT_META_DATA, &metaData) != ERROR_ok || metaData == nullptr) {
            // Unknown listener: it might have a TRE plugin that cannot take the band apart, so do not send it
            blocked = "cannot read what client " + std::to_string(*client) + " runs";
            break;
        }
        const tre::presence::Peer peer = tre::presence::parsePeer(metaData);
        ts3Functions.freeMemory(metaData);
        if (!tre::presence::listenersUnderstandBackground({peer})) {
            blocked = "client " + std::to_string(*client) + " has TRE " + (peer.version.empty() ? std::string("(unknown version)") : peer.version)
                + ", which cannot take the battlefield sound apart";
            break;
        }
    }
    ts3Functions.freeMemory(clients);
    if (!blocked.empty()) {
        return refuse(blocked);
    }
    return true;
}

bool CTS3Client::getVAD() {
    char *data;
    bool returnValue = false;
    uint32_t res = ts3Functions.getPreProcessorConfigValue(treServer(), "vad", &data);
    if (!res) {
        if (!strcmp(data, "true")) {
            returnValue = true;
        }
        ts3Functions.freeMemory(data);
    }
    return returnValue;
}

acre::Result CTS3Client::localStartSpeaking(const acre::Speaking speakingType_) {
    this->localStartSpeaking(speakingType_, "");
    return acre::Result::ok;
}

acre::Result CTS3Client::localStartSpeaking(const acre::Speaking speakingType_, std::string radioId_) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (!CEngine::getInstance()->getGameServer()->getConnected()) return acre::Result::error;
    bool stopDirectSpeaking = false;

    /* Open or close the microphone. If the microphone is still active, stop direct speaking before
     * starting the new PTT method: radio/god speaking. In theory this would not be needed for intercom since
     * at the moment it is a direct speak with audio effect. However, it is planned to have intercoms converted
     * to components and unique IDs.
     */
    if ((speakingType_ == acre::Speaking::radio) || (speakingType_ == acre::Speaking::intercom) || (speakingType_ == acre::Speaking::god) || (speakingType_ == acre::Speaking::zeus)) {
        if (speakingType_ == acre::Speaking::radio) {
            this->setRadioPTTDown(true);
            this->setOnRadio(true);
        } else if (speakingType_ == acre::Speaking::intercom) {
            this->setIntercomPTTDown(true);
        } else if (speakingType_ == acre::Speaking::god) {
            this->setGodPTTDown(true);
            this->setOnRadio(true);
        } else if (speakingType_ == acre::Speaking::zeus) {
            this->setZeusPTTDown(true);
            this->setOnRadio(true);
        }

        m_keyedSpeaking = speakingType_;
        if (speakingType_ == acre::Speaking::radio) m_keyedRadioId = radioId_;

        if (!this->getVAD()) {
            if (!this->getDirectFirst()) {
                this->microphoneOpen(true);
            } else {
                stopDirectSpeaking = true;
            }
        } else if (this->getVAD() && (this->getTsSpeakingState() == STATUS_TALKING)) {
            stopDirectSpeaking = true;
        }
    }

    if (stopDirectSpeaking) {
        CEngine::getInstance()->localStopSpeaking();
    }
    CEngine::getInstance()->localStartSpeaking(speakingType_, radioId_);
    return acre::Result::ok;
}

acre::Speaking CTS3Client::heldSpeakingKey() {
    if (this->getRadioPTTDown()) return acre::Speaking::radio;
    if (this->getGodPTTDown()) return acre::Speaking::god;
    if (this->getZeusPTTDown()) return acre::Speaking::zeus;
    if (this->getIntercomPTTDown()) return acre::Speaking::intercom;
    return acre::Speaking::unknown;
}

acre::Result CTS3Client::localStopSpeaking(const acre::Speaking speakingType_) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);

    // A key that is not held has nothing to stop: whatever is being said belongs to another key or to direct speech
    switch (speakingType_) {
        case acre::Speaking::god:
            if (!this->getGodPTTDown()) return acre::Result::ok;
            this->setGodPTTDown(false);
            break;
        case acre::Speaking::zeus:
            if (!this->getZeusPTTDown()) return acre::Result::ok;
            this->setZeusPTTDown(false);
            break;
        case acre::Speaking::radio:
            if (!this->getRadioPTTDown()) return acre::Result::ok;
            this->setRadioPTTDown(false);
            break;
        case acre::Speaking::intercom:
            if (!this->getIntercomPTTDown()) return acre::Result::ok;
            this->setIntercomPTTDown(false);
            break;
        case acre::Speaking::unknown:
            this->setRadioPTTDown(false);
            this->setIntercomPTTDown(false);
            this->setGodPTTDown(false);
            this->setZeusPTTDown(false);
            break;
        default:
            // Direct speech ended
            CEngine::getInstance()->localStopSpeaking();
            return acre::Result::ok;
    }

    // Another key is still held: the microphone stays open. Go back to that key if the released one was pressed last.
    const acre::Speaking held = this->heldSpeakingKey();
    if (held != acre::Speaking::unknown) {
        this->setOnRadio(held != acre::Speaking::intercom);
        if (m_keyedSpeaking == speakingType_) {
            m_keyedSpeaking = held;
            CEngine::getInstance()->localStopSpeaking();
            CEngine::getInstance()->localStartSpeaking(held, held == acre::Speaking::radio ? m_keyedRadioId : "");
        }
        return acre::Result::ok;
    }
    m_keyedSpeaking = acre::Speaking::unknown;

    bool resendDirectSpeaking = false;
    if (this->getVAD()) {
        this->setOnRadio(false);
        resendDirectSpeaking = this->getTsSpeakingState() == STATUS_TALKING;
    } else if (!this->getInputActive() && this->getDirectFirst()) {
        // TeamSpeak's own push-to-talk was held before the key and still is
        this->setOnRadio(false);
        resendDirectSpeaking = speakingType_ != acre::Speaking::unknown;
    } else {
        this->microphoneOpen(false);
        this->setDirectFirst(false);
        // While talking, TeamSpeak still reports the end. With a muted microphone it never reported a start.
        if (this->getTsSpeakingState() != STATUS_TALKING) this->setOnRadio(false);
    }

    CEngine::getInstance()->localStopSpeaking();
    if (resendDirectSpeaking) {
        CEngine::getInstance()->localStartSpeaking(acre::Speaking::direct);
    }

    return acre::Result::ok;
}

acre::Result CTS3Client::enableMicrophone(const bool status_) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (status_ && !m_mutedInput) return acre::Result::ok;
    if (!status_ && !CEngine::getInstance()->getGameServer()->getConnected()) return acre::Result::error;
    const uint64 tab = treServer();
    int current = 0;
    if (ts3Functions.getClientSelfVariableAsInt(tab, CLIENT_INPUT_MUTED, &current) != ERROR_ok)
        return acre::Result::error;
    const int desired = status_ ? MUTEINPUT_NONE : MUTEINPUT_MUTED;
    if (current == desired) {
        if (status_) m_mutedInput = false;
        return acre::Result::ok;
    }
    if (ts3Functions.setClientSelfVariableAsInt(tab, CLIENT_INPUT_MUTED, desired) != ERROR_ok)
        return acre::Result::error;
    if (!status_) {
        m_mutedInput = true;
        m_mutedInputTab = tab;
    }
    const auto result = ts3Functions.flushClientSelfUpdates(tab, nullptr);
    if (result != ERROR_ok && result != ERROR_ok_no_update) return acre::Result::error;
    m_mutedInput = !status_;
    return acre::Result::ok;
}

void CTS3Client::releaseGameInput() {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (getInputActive()) microphoneOpen(false);
    setRadioPTTDown(false);
    setIntercomPTTDown(false);
    setGodPTTDown(false);
    setZeusPTTDown(false);
    m_keyedSpeaking = acre::Speaking::unknown;
    setMainPTTDown(false);
    setDirectFirst(false);
    setOnRadio(false);
    setTsSpeakingState(STATUS_NOT_TALKING);
    if (CEngine::getInstance()->getSelf()->getSpeaking()) CEngine::getInstance()->localStopSpeaking();
    enableMicrophone(true);
}

acre::Result CTS3Client::playSound(std::string path_, acre::vec3_fp32_t position_, const float32_t volume_, const int32_t looping_) {

    if (!PathFileExistsA(path_.c_str())) {
        return acre::Result::error;
    }

    char soundpackDb[32];
    uint32_t ret = 0u;
    uint32_t res = ts3Functions.getClientSelfVariableAsInt(treServer(), CLIENT_OUTPUT_MUTED, (int32_t *) &ret);
    if (res != ERROR_ok) {
        char* errorMsg;
        if (ts3Functions.getErrorMessage(res, &errorMsg) == ERROR_ok) {
            LOG("Error checking playback status: %s\n", errorMsg);
            ts3Functions.freeMemory(errorMsg);
        }
        return acre::Result::error;
    }

    if (ret > 0) {
        return acre::Result::ok;
    }

    // create a volume ranged from -40 to 0dB change
    _snprintf_s(soundpackDb, 32, "%f", (-40.0f + (40.0f * volume_) ) );
    // change the soundpack volume for this squawks volume
    ts3Functions.setPlaybackConfigValue(treServer(),
        "volume_factor_wave",
        soundpackDb);

    TS3_VECTOR vector = {position_.x, position_.z, position_.y};

    TRACE("HIT [%f,%f,%f]", vector.x, vector.z, vector.y);
    uint64_t playHandle;
    ret = ts3Functions.playWaveFileHandle(treServer(),
        path_.c_str(),
        looping_,
        &playHandle);
    ret = ts3Functions.set3DWaveAttributes(treServer(),
        playHandle,
        &vector);
    return acre::Result::ok;
}

std::string CTS3Client::getUniqueId( ) {
    char *uniqueId;
    std::string serverUniqueId = "";

    uint32_t res = ts3Functions.getServerVariableAsString(treServer(), VIRTUALSERVER_UNIQUE_IDENTIFIER, &uniqueId);
    if (res == ERROR_ok) {
        serverUniqueId = std::string(uniqueId);
        if (uniqueId) {
            ts3Functions.freeMemory(uniqueId);
        }
    }
    return serverUniqueId;
}

std::string CTS3Client::getServerName(void) {
    char *serverName;
    std::string serverNameString = "";

    uint32_t res = ts3Functions.getServerVariableAsString(treServer(), VIRTUALSERVER_NAME, &serverName);
    if (res == ERROR_ok) {
        serverNameString = std::string(serverName);
        if (serverName) {
            ts3Functions.freeMemory(serverName);
        }
    }
    return serverNameString;
}

std::string CTS3Client::getChannelName(void) {
    anyID clientId;
    uint64_t currentChannelId = INVALID_TS3_CHANNEL;

    std::string channelNameString = "";
    char *channelName;

    if (ts3Functions.getClientID(treServer(), &clientId) == ERROR_ok) {
        if (ts3Functions.getChannelOfClient(treServer(), clientId, &currentChannelId) == ERROR_ok ) {
            if (ts3Functions.getChannelVariableAsString(treServer(), currentChannelId, CHANNEL_NAME, &channelName) == ERROR_ok) {
                if (channelName){
                    channelNameString = std::string(channelName);
                    ts3Functions.freeMemory(channelName);
                }
            }
        }
    }
    return channelNameString;
}

std::string CTS3Client::getChannelUniqueID(void) {
    anyID clientId;
    uint64_t currentChannelId = INVALID_TS3_CHANNEL;

    std::string channelNameString = "";
    char *channelName;

    if (ts3Functions.getClientID(treServer(), &clientId) == ERROR_ok) {
        if (ts3Functions.getChannelOfClient(treServer(), clientId, &currentChannelId) == ERROR_ok ) {
            if (ts3Functions.getChannelVariableAsString(treServer(), currentChannelId, CHANNEL_UNIQUE_IDENTIFIER, &channelName) == ERROR_ok) {
                if (channelName){
                    channelNameString = std::string(channelName);
                    ts3Functions.freeMemory(channelName);
                }
            }
        }
    }
    return channelNameString;
}


std::string CTS3Client::getConfigFilePath(void) {
    char tempPath[MAX_PATH - 14];

    ts3Functions.getConfigPath(tempPath, MAX_PATH - 14);

    // TeamSpeak returns the config path as UTF-8.
    std::string tempFolder = std::string(tempPath);
    tempFolder += "\\tre";
    const std::wstring tempFolderWide = acre::utf8ToWide(tempFolder);
    if (!PathFileExistsW(tempFolderWide.c_str())) {
        if (!CreateDirectoryW(tempFolderWide.c_str(), NULL)) {
            LOG("ERROR: UNABLE TO CREATE TEMP DIR");
        }
    }

    return tempFolder;
}

std::string CTS3Client::getTempFilePath( void ) {
    wchar_t tempPath[MAX_PATH + 1] = {};
    GetTempPathW(MAX_PATH + 1, tempPath);
    std::string tempFolder = acre::wideToUtf8(tempPath);
    tempFolder += "\\tre";
    const std::wstring tempFolderWide = acre::utf8ToWide(tempFolder);
    if (!PathFileExistsW(tempFolderWide.c_str())) {
        if (!CreateDirectoryW(tempFolderWide.c_str(), NULL)) {
            LOG("ERROR: UNABLE TO CREATE TEMP DIR");
        }
    }

    return tempFolder;
}

acre::Result CTS3Client::microphoneOpen(bool status_) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (status_ && !CEngine::getInstance()->getGameServer()->getConnected()) return acre::Result::error;
    if (!status_ && !getInputActive()) return acre::Result::ok;
    const int micStatus = status_ ? INPUT_ACTIVE : INPUT_DEACTIVATED;
    uint32_t res = ts3Functions.setClientSelfVariableAsInt(treServer(), CLIENT_INPUT_DEACTIVATED, micStatus);
    if (res != ERROR_ok) {
        char* errorMsg;
        if (ts3Functions.getErrorMessage(res, &errorMsg) == ERROR_ok) {
            LOG("STOP TALKING: Error toggling push-to-talk: %s\n", errorMsg);
            ts3Functions.freeMemory(errorMsg);
        }
        return acre::Result::error;
    }

    if (status_) setInputActive(true);
    res = ts3Functions.flushClientSelfUpdates(treServer(), NULL);
    if (!(res == ERROR_ok || res == ERROR_ok_no_update)) {
        char* errorMsg;
        if (ts3Functions.getErrorMessage(res, &errorMsg) == ERROR_ok) {
            LOG("STOP TALKING: Error flushing after toggling push-to-talk: %s\n", errorMsg);
            ts3Functions.freeMemory(errorMsg);
        }
        return acre::Result::error;
    }
    setInputActive(status_);
    return acre::Result::ok;
}

acre::Result CTS3Client::unMuteAll( void ) {
    std::lock_guard<std::mutex> lock(m_muteMutex);
    if (m_gameMutes.empty() && m_refusedUnmutes.empty()) return acre::Result::ok;
    const uint64 tab = treServer();
    anyID *online = nullptr;
    if (ts3Functions.getClientList(tab, &online) != ERROR_ok || online == nullptr) return acre::Result::error;
    std::vector<anyID> clients;
    for (const anyID *client = online; *client != 0; ++client) {
        if (isGameMute(uniqueIdOf(tab, *client))) clients.push_back(*client);
    }
    ts3Functions.freeMemory(online);
    // Whoever is offline stays on the list, still muted when they come back
    return requestUnmute(tab, clients);
}

acre::Result CTS3Client::moveToServerTS3Channel() {
    if (!CAcreSettings::getInstance()->getDisableTS3ChannelSwitch()) {
        anyID clientId;
        std::vector<std::string> details = getTs3ChannelDetails();

        if (ts3Functions.getClientID(treServer(), &clientId) == ERROR_ok) {
            uint64_t currentChannelId = INVALID_TS3_CHANNEL;
            if (ts3Functions.getChannelOfClient(treServer(), clientId, &currentChannelId) == ERROR_ok && getPreviousTSChannel() == INVALID_TS3_CHANNEL) {
                setPreviousTSChannel(currentChannelId);
            }

            const uint64_t channelId = findChannelByNames(details);
            if ((channelId != INVALID_TS3_CHANNEL) && (channelId != currentChannelId)) {
                std::string password = "acre";
                if (details.at(1) != "" && details.at(0) != "") {
                    password = details.at(1);
                }
                ts3Functions.requestClientMove(treServer(), clientId, channelId, password.c_str(), nullptr);
            }
        }
    }
    setShouldSwitchTS3Channel(false);
    return acre::Result::ok;
}

acre::Result CTS3Client::moveToPreviousTS3Channel() {
    if (!CAcreSettings::getInstance()->getDisableTS3ChannelSwitch()) {
        anyID clientId;
        if (ts3Functions.getClientID(treServer(), &clientId) == ERROR_ok) {
            uint64_t currentChannelId = INVALID_TS3_CHANNEL;
            if (ts3Functions.getChannelOfClient(treServer(), clientId, &currentChannelId) == ERROR_ok) {
                const uint64_t channelId = getPreviousTSChannel();
                if (channelId != INVALID_TS3_CHANNEL && channelId != currentChannelId) {
                    ts3Functions.requestClientMove(treServer(), clientId, channelId, "", nullptr);
                }
            }
        }
        setPreviousTSChannel(INVALID_TS3_CHANNEL);
    }
    return acre::Result::ok;
}

uint64_t CTS3Client::findChannelByNames(std::vector<std::string> details_) {
    uint64_t *channelList;
    if (ts3Functions.getChannelList(treServer(), &channelList) == ERROR_ok) {
        uint64_t channelId = INVALID_TS3_CHANNEL;
        uint64_t defaultChannelId = INVALID_TS3_CHANNEL;
        std::map<uint64, std::string> channelMap;
        std::string name = details_.at(2);
        if (details_.at(0) != "") {
            name = details_.at(0);
        }
        while (*channelList) {
            channelId = *channelList;
            channelList++;
            char* channelName;
            if (ts3Functions.getChannelVariableAsString(treServer(), channelId, CHANNEL_NAME, &channelName) == ERROR_ok) {
                std::string channelNameString = std::string(channelName);
                if (channelNameString.find(DEFAULT_TS3_CHANNEL) != -1 || (details_.at(0) != "" && channelNameString == name)) {
                    if (channelNameString == DEFAULT_TS3_CHANNEL) {
                        defaultChannelId = channelId;
                    }
                    channelMap.emplace(channelId, channelNameString);
                }
            }
        }

        uint64_t bestChannelId = INVALID_TS3_CHANNEL;
        int32_t bestMatches = 0;
        int32_t bestDistance = 10;
        for (auto& element : channelMap) {
            std::string fullChannelName = element.second;
            // Full comparison
            if (fullChannelName.compare(name) == 0) {
                bestChannelId = element.first;
                break;
            }
            const std::string cleanChannelName = removeSubstrings(fullChannelName, DEFAULT_TS3_CHANNEL);
            // Word comparison
            const int32_t matches = getWordMatches(cleanChannelName, name);
            if (matches > bestMatches) {
                bestMatches = matches;
                bestChannelId = element.first;
                continue;
            }
            // Char comparison
            const int32_t distance = levenshteinDistance(cleanChannelName, name);
            if (distance <= bestDistance) {
                bestDistance = distance;
                bestChannelId = element.first;
            }
        }
        if (bestChannelId == INVALID_TS3_CHANNEL) {
            if (details_.at(0) != "") {
                details_.at(0) = "";
                bestChannelId = findChannelByNames(details_);
            } else if (defaultChannelId != INVALID_TS3_CHANNEL) {
                bestChannelId = defaultChannelId;
            }
        }
        return bestChannelId;
    }
    return INVALID_TS3_CHANNEL;
}

unsigned int CTS3Client::getWordMatches(const std::string& string1_, const std::string& string2_) {
    std::vector<std::string> words1, words2;
    std::string temp;
    std::stringstream stringstream1(string1_);
    while (stringstream1 >> temp) {
        words1.push_back(temp);
    }
    std::stringstream stringstream2(string2_);
    while (stringstream2 >> temp) {
        words2.push_back(temp);
    }

    int32_t matches = 0;
    for (auto& word1 : words1) {
        for (auto& word2 : words2) {
            if (word1 == word2) {
                matches++;
            }
        }
    }
    return matches;
}

uint32_t CTS3Client::levenshteinDistance(const std::string& string1_, const std::string& string2_) {
    int32_t length1 = string1_.size();
    const int32_t length2 = string2_.size();

    const decltype(length1) columnStart = decltype(length1)(1);

    decltype(length1)*const column = new decltype(length1)[length1 + 1];
    std::iota(column + columnStart, column + length1 + 1, columnStart);

    for (auto x = columnStart; x <= length2; x++) {
        column[0] = x;
        int32_t lastDiagonal = x - columnStart;
        for (auto y = columnStart; y <= length1; y++) {
            const int32_t oldDiagonal = column[y];
            const std::initializer_list<int32_t> possibilities = {
                column[y] + 1,
                column[y - 1] + 1,
                lastDiagonal + (string1_[y - 1] == string2_[x - 1] ? 0 : 1)
            };
            column[y] = min(possibilities);
            lastDiagonal = oldDiagonal;
        }
    }
    const int32_t result = column[length1];
    delete[] column;
    return result;
}

std::string CTS3Client::removeSubstrings(std::string string_, std::string substring_) {
    const std::string::size_type substringLength = substring_.length();
    for (auto iterator = string_.find(substring_);
         iterator != std::string::npos;
         iterator = string_.find(substring_))
        string_.erase(iterator, substringLength);
    return string_;
}

acre::Result CTS3Client::updateTs3ChannelDetails(std::vector<std::string> details_) {
    setTs3ChannelDetails(details_);
    if (!details_.empty()) {
        updateShouldSwitchTS3Channel(true);
    }
    return acre::Result::ok;
}

acre::Result CTS3Client::updateShouldSwitchTS3Channel(const bool state_) {
    setShouldSwitchTS3Channel(state_);
    return acre::Result::ok;
}

bool CTS3Client::shouldSwitchTS3Channel() {
    return getShouldSwitchTS3Channel();
}
