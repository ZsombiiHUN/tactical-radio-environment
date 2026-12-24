#include "ManpackClient.h"

#include "AcreSettings.h"
#include "Engine.h"
#include "Log.h"
#include "NamedPipeServer.h"
#include "PipeNames.h"
#include "TrePresence.h"
#include "Utf8Path.h"

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <map>
#include <sstream>
#include <vector>

namespace {
    constexpr ManpackChannelId kNoChannel = 0;
    // Missions without a channel in their settings use the best match among the channels with this in their name
    const std::string kDefaultChannel = "ACRE";
    // Below this Opus has no bits for the band above the voice (RadioBackground.h, tre::presence::codecCarriesBackground)
    constexpr int32_t kBackgroundBitrate = 32000;
    constexpr auto kTick = std::chrono::milliseconds(100);

    bool gameConnected() {
        IServer *const game = CEngine::getInstance()->getGameServer();
        return game != nullptr && game->getConnected();
    }

    // A string from one of Manpack's functions that fill a buffer and return the size they need
    template <typename Get>
    std::string readString(const Get &get) {
        std::string text(256, '\0');
        size_t size = get(&text[0], text.size());
        while (size > text.size()) {
            text.resize(size);
            size = get(&text[0], text.size());
        }
        text.resize(size > 0 ? size - 1 : 0);
        return text;
    }

    template <typename Id, typename Get>
    std::vector<Id> readIds(const Get &get) {
        std::vector<Id> ids(64);
        size_t count = get(ids.data(), ids.size());
        while (count > ids.size()) {
            ids.resize(count);
            count = get(ids.data(), ids.size());
        }
        ids.resize(count);
        return ids;
    }

    std::vector<ManpackClientId> clientsIn(const ManpackChannelId channel) {
        return readIds<ManpackClientId>([channel](ManpackClientId *ids, const size_t capacity) {
            return manpack->get_clients(manpack, channel, ids, capacity);
        });
    }

    std::string channelName(const ManpackChannelId channel) {
        return readString([channel](char *buffer, const size_t capacity) {
            return manpack->get_channel_string(manpack, channel, MANPACK_CHANNEL_NAME, buffer, capacity);
        });
    }

    std::string serverString(const int32_t field) {
        return readString([field](char *buffer, const size_t capacity) {
            return manpack->get_server_string(manpack, field, buffer, capacity);
        });
    }

    std::vector<std::string> words(const std::string &text) {
        std::istringstream stream(text);
        std::vector<std::string> result;
        for (std::string word; stream >> word;) {
            result.push_back(word);
        }
        return result;
    }

    int wordMatches(const std::string &a, const std::string &b) {
        const std::vector<std::string> wordsB = words(b);
        int matches = 0;
        for (const std::string &word : words(a)) {
            matches += static_cast<int>(std::count(wordsB.begin(), wordsB.end(), word));
        }
        return matches;
    }

    // Levenshtein distance: how many letters to add, remove or replace
    int editDistance(const std::string &a, const std::string &b) {
        std::vector<int> row(a.size() + 1);
        for (size_t i = 0; i < row.size(); ++i) {
            row[i] = static_cast<int>(i);
        }
        for (size_t j = 1; j <= b.size(); ++j) {
            int diagonal = row[0];
            row[0] = static_cast<int>(j);
            for (size_t i = 1; i <= a.size(); ++i) {
                const int above = row[i];
                row[i] = (std::min)({above + 1, row[i - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1)});
                diagonal = above;
            }
        }
        return row[a.size()];
    }

    // The channel for a mission, by the same rules as the TeamSpeak plugin (CTS3Client::findChannelByNames): the
    // channel from the mission's settings, else the channel with "ACRE" in its name that fits the server's name best,
    // else the one called just "ACRE".
    ManpackChannelId findChannel(const std::string &wanted, const std::string &gameServer) {
        const std::string &name = wanted.empty() ? gameServer : wanted;
        std::map<ManpackChannelId, std::string> candidates;
        ManpackChannelId fallback = kNoChannel;
        const std::vector<ManpackChannelId> channels = readIds<ManpackChannelId>([](ManpackChannelId *ids, const size_t capacity) {
            return manpack->get_channels(manpack, ids, capacity);
        });
        for (const ManpackChannelId channel : channels) {
            const std::string channelText = channelName(channel);
            if (channelText == kDefaultChannel) {
                fallback = channel;
            }
            if (channelText.find(kDefaultChannel) != std::string::npos || (!wanted.empty() && channelText == wanted)) {
                candidates.emplace(channel, channelText);
            }
        }

        ManpackChannelId best = kNoChannel;
        int bestMatches = 0;
        int bestDistance = 10;
        for (const auto &candidate : candidates) {
            if (candidate.second == name) {
                return candidate.first;
            }
            std::string cleaned = candidate.second;
            for (size_t at = cleaned.find(kDefaultChannel); at != std::string::npos; at = cleaned.find(kDefaultChannel)) {
                cleaned.erase(at, kDefaultChannel.size());
            }
            const int matches = wordMatches(cleaned, name);
            if (matches > bestMatches) {
                bestMatches = matches;
                best = candidate.first;
                continue;
            }
            const int distance = editDistance(cleaned, name);
            if (distance <= bestDistance) {
                bestDistance = distance;
                best = candidate.first;
            }
        }
        if (best != kNoChannel) {
            return best;
        }
        return wanted.empty() ? fallback : findChannel("", gameServer);
    }

    // Whether some process serves this pipe already
    bool pipeExists(const char *const name) {
        return WaitNamedPipeA(name, 1) || GetLastError() != ERROR_FILE_NOT_FOUND;
    }
}

acre::Result CManpackClient::initialize() {
    setState(acre::State::stopped);
    return acre::Result::ok;
}

acre::Result CManpackClient::start(const acre::id_t) {
    if (m_thread.joinable()) {
        return acre::Result::error;
    }
    {
        std::lock_guard<std::mutex> lock(m_channelMutex);
        m_previousChannel = kNoChannel;
    }
    m_shouldSwitchChannel = false;
    setState(acre::State::starting);
    m_thread = std::thread(&CManpackClient::run, this);
    return acre::Result::ok;
}

acre::Result CManpackClient::stop() {
    if (!m_thread.joinable()) {
        return acre::Result::ok;
    }
    setState(acre::State::stopping);
    m_thread.join();
    CEngine::getInstance()->stop();
    if (m_mark != nullptr) {
        CloseHandle(m_mark);
        m_mark = nullptr;
    }
    setState(acre::State::stopped);
    return acre::Result::ok;
}

bool CManpackClient::waitForPipes() const {
    int waited = 0;
    while (getState() == acre::State::starting) {
        if (!pipeExists(FROM_PIPENAME) && !pipeExists(TO_PIPENAME)) {
            return true;
        }
        // The game may hold on to the pipes for a moment after a reconnect, so do not speak up at once
        if (++waited == 30) {
            manpack->log(manpack, MANPACK_LOG_WARNING,
                "Another program is connected to the game, probably TRE in TeamSpeak. Close it, and TRE starts here.");
        }
        std::this_thread::sleep_for(kTick);
    }
    return false;
}

void CManpackClient::run() {
    if (!waitForPipes()) {
        return;
    }
    m_mark = CreateMutexA(nullptr, FALSE, CNamedPipeServer::manpackMark(FROM_PIPENAME).c_str());
    CEngine::getInstance()->start(getSelfId());
    acre::State expected = acre::State::starting;
    if (!m_state.compare_exchange_strong(expected, acre::State::running)) {
        return; // stopped meanwhile
    }
    manpack->log(manpack, MANPACK_LOG_INFO, "TRE is ready for the game");

    std::string published;
    bool inGame = false;
    while (getState() == acre::State::running) {
        if (gameConnected() != inGame) {
            inGame = !inGame;
            setInGame(inGame);
        }
        // Shows others that this player has TRE, and which version (TrePresence.h)
        const std::string data = tre::presence::kStart
            + tre::presence::buildMetadata(ACRE_VERSION, gameConnected(), !CAcreSettings::getInstance()->getDisableHrtf())
            + tre::presence::kEnd;
        if (data != published && manpack->set_own_data(manpack, data.c_str())) {
            published = data;
        }
        // Events report most changes; this catches a key pressed in the very moment the radio let go of the
        // microphone, and a player who was already talking when the game connected
        updateDirectSpeech();
        std::this_thread::sleep_for(kTick);
    }
    if (inGame) {
        setInGame(false);
    }
}

void CManpackClient::setInGame(const bool inGame) {
    if (manpack->size > offsetof(ManpackHost, set_in_game)) { // new in Manpack 0.3
        manpack->set_in_game(manpack, inGame ? 1 : 0);
    }
}

acre::id_t CManpackClient::getSelfId() const {
    return manpack->get_own_client(manpack);
}

// ---------------------------------------------------------------- muting others

acre::Result CManpackClient::setMuted(const acre::id_t id, const bool muted) {
    return setMuted(std::list<acre::id_t>{id}, muted);
}

acre::Result CManpackClient::setMuted(std::list<acre::id_t> idList, const bool muted) {
    if (muted && !gameConnected()) {
        return acre::Result::error;
    }
    // Manpack keeps the player's own mutes apart, and drops these when a client leaves or the connection ends
    std::vector<ManpackClientId> ids(idList.begin(), idList.end());
    // The game may name someone who just left, and their ID can go to somebody else
    ids.erase(std::remove_if(ids.begin(), ids.end(), [](const ManpackClientId id) {
        return manpack->get_client_int(manpack, id, MANPACK_CLIENT_CHANNEL) < 0;
    }), ids.end());
    manpack->set_clients_muted(manpack, ids.data(), ids.size(), muted ? 1 : 0);
    return acre::Result::ok;
}

std::vector<ManpackClientId> CManpackClient::clients() {
    return clientsIn(0);
}

acre::Result CManpackClient::getMuted(const acre::id_t id) {
    return manpack->get_client_int(manpack, id, MANPACK_CLIENT_MUTED_BY_PLUGIN) == 1 ? acre::Result::ok : acre::Result::error;
}

acre::Result CManpackClient::unMuteAll() {
    const std::vector<ManpackClientId> ids = clients();
    manpack->set_clients_muted(manpack, ids.data(), ids.size(), 0);
    return acre::Result::ok;
}

// ---------------------------------------------------------------- the microphone

acre::Result CManpackClient::enableMicrophone(const bool status) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (!status && !gameConnected()) {
        return acre::Result::error;
    }
    m_blocked = !status;
    manpack->set_mic_blocked(manpack, m_blocked ? 1 : 0);
    return acre::Result::ok;
}

acre::Result CManpackClient::microphoneOpen(const bool status) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (status && !gameConnected()) {
        return acre::Result::error;
    }
    manpack->set_mic_open(manpack, status ? 1 : 0);
    return acre::Result::ok;
}

void CManpackClient::releaseGameInput() {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    for (PushToTalk &ptt : m_pushToTalk) {
        ptt.down = false;
    }
    microphoneOpen(false);
    if (CEngine::getInstance()->getSelf()->getSpeaking()) {
        CEngine::getInstance()->localStopSpeaking();
    }
    enableMicrophone(true);
}

CManpackClient::PushToTalk *CManpackClient::pushToTalk(const acre::Speaking speakingType) {
    const auto found = std::find_if(m_pushToTalk.begin(), m_pushToTalk.end(), [speakingType](const PushToTalk &ptt) {
        return ptt.type == speakingType;
    });
    return found == m_pushToTalk.end() ? nullptr : &*found;
}

const CManpackClient::PushToTalk *CManpackClient::heldPushToTalk() const {
    const auto found = std::find_if(m_pushToTalk.begin(), m_pushToTalk.end(), [](const PushToTalk &ptt) { return ptt.down; });
    return found == m_pushToTalk.end() ? nullptr : &*found;
}

acre::Result CManpackClient::localStartSpeaking(const acre::Speaking speakingType) {
    return localStartSpeaking(speakingType, "");
}

acre::Result CManpackClient::localStartSpeaking(const acre::Speaking speakingType, const std::string radioId) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    if (!gameConnected()) {
        return acre::Result::error;
    }
    CEngine *const engine = CEngine::getInstance();
    if (PushToTalk *const ptt = pushToTalk(speakingType)) {
        ptt->down = true;
        ptt->radioId = radioId;
        // Also with voice activation: a held radio key means transmit, and the first syllable is not cut off
        microphoneOpen(true);
        if (engine->getSelf()->getSpeaking() && engine->getSelf()->getSpeakingType() == acre::Speaking::direct) {
            engine->localStopSpeaking();
        }
    }
    return engine->localStartSpeaking(speakingType, radioId);
}

acre::Result CManpackClient::localStopSpeaking(const acre::Speaking speakingType) {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    for (PushToTalk &ptt : m_pushToTalk) {
        if (speakingType == acre::Speaking::unknown || ptt.type == speakingType) {
            ptt.down = false;
        }
    }
    CEngine *const engine = CEngine::getInstance();
    engine->localStopSpeaking();
    if (const PushToTalk *const held = heldPushToTalk()) {
        engine->localStartSpeaking(held->type, held->radioId);
    } else {
        microphoneOpen(false);
        updateDirectSpeech();
    }
    return acre::Result::ok;
}

void CManpackClient::updateDirectSpeech() {
    std::lock_guard<std::recursive_mutex> lock(m_inputMutex);
    CEngine *const engine = CEngine::getInstance();
    if (getState() != acre::State::running || engine->getState() != acre::State::running || !gameConnected()
        || engine->getSoundSystemOverride() || heldPushToTalk() != nullptr) {
        return;
    }
    const bool talking = !m_blocked && manpack->get_local_int(manpack, MANPACK_LOCAL_USER_TALKING) == 1;
    const bool speaking = engine->getSelf()->getSpeaking() != FALSE;
    if (talking && !speaking) {
        engine->localStartSpeaking(acre::Speaking::direct);
    } else if (!talking && speaking) {
        engine->localStopSpeaking();
    }
}

// ---------------------------------------------------------------- radio background

// Radio background (ACRE2Core/RadioBackground.h): the channel must carry the band above the voice, and every TRE
// listener in the channel must be able to take it apart (TrePresence.h), or they would hear it as a hiss.
bool CManpackClient::radioBackgroundAllowed(std::string *reason) {
    const auto refuse = [reason](const std::string &why) {
        if (reason != nullptr) {
            *reason = why;
        }
        return false;
    };
    const ManpackChannelId channel = ownChannel();
    if (channel == kNoChannel) {
        return refuse("not in a Manpack channel");
    }
    const int32_t bitrate = manpack->get_channel_int(manpack, channel, MANPACK_CHANNEL_BITRATE);
    if (bitrate < kBackgroundBitrate) {
        return refuse("channel bitrate " + std::to_string(bitrate) + ", needs " + std::to_string(kBackgroundBitrate));
    }
    for (const ManpackClientId client : clientsIn(channel)) {
        if (client == getSelfId()) {
            continue;
        }
        const std::string data = readString([client](char *buffer, const size_t capacity) {
            return manpack->get_client_data(manpack, client, buffer, capacity);
        });
        const tre::presence::Peer peer = tre::presence::parsePeer(data.c_str());
        if (!tre::presence::listenersUnderstandBackground({peer})) {
            return refuse("client " + std::to_string(client) + " has TRE "
                + (peer.version.empty() ? std::string("(unknown version)") : peer.version)
                + ", which cannot take the battlefield sound apart");
        }
    }
    return true;
}

// ---------------------------------------------------------------- channels

ManpackChannelId CManpackClient::ownChannel() const {
    const int32_t channel = manpack->get_client_int(manpack, getSelfId(), MANPACK_CLIENT_CHANNEL);
    return channel > 0 ? static_cast<ManpackChannelId>(channel) : kNoChannel;
}

acre::Result CManpackClient::moveToServerTS3Channel() {
    m_shouldSwitchChannel = false;
    std::lock_guard<std::mutex> lock(m_channelMutex);
    if (CAcreSettings::getInstance()->getDisableTS3ChannelSwitch() || m_channelDetails.size() < 3) {
        return acre::Result::ok;
    }
    const ManpackChannelId current = ownChannel();
    if (current == kNoChannel) {
        return acre::Result::error;
    }
    if (m_previousChannel == kNoChannel) {
        m_previousChannel = current;
    }
    const std::string &wanted = m_channelDetails[0];
    const std::string &password = m_channelDetails[1];
    const ManpackChannelId channel = findChannel(wanted, m_channelDetails[2]);
    if (channel != kNoChannel && channel != current) {
        manpack->join_channel(manpack, channel, (wanted.empty() || password.empty()) ? "acre" : password.c_str());
    }
    return acre::Result::ok;
}

acre::Result CManpackClient::moveToPreviousTS3Channel() {
    std::lock_guard<std::mutex> lock(m_channelMutex);
    if (CAcreSettings::getInstance()->getDisableTS3ChannelSwitch()) {
        return acre::Result::ok;
    }
    if (m_previousChannel != kNoChannel && m_previousChannel != ownChannel()) {
        manpack->join_channel(manpack, m_previousChannel, "");
    }
    m_previousChannel = kNoChannel;
    return acre::Result::ok;
}

acre::Result CManpackClient::updateTs3ChannelDetails(std::vector<std::string> details) {
    const bool usable = !details.empty();
    {
        std::lock_guard<std::mutex> lock(m_channelMutex);
        m_channelDetails = std::move(details);
    }
    if (usable) {
        m_shouldSwitchChannel = true;
    }
    return acre::Result::ok;
}

acre::Result CManpackClient::updateShouldSwitchTS3Channel(const bool state) {
    m_shouldSwitchChannel = state;
    return acre::Result::ok;
}

bool CManpackClient::shouldSwitchTS3Channel() {
    return m_shouldSwitchChannel;
}

// ---------------------------------------------------------------- names, folders, sounds

std::string CManpackClient::getUniqueId() {
    return serverString(MANPACK_SERVER_UID);
}

std::string CManpackClient::getServerName() {
    return serverString(MANPACK_SERVER_NAME);
}

std::string CManpackClient::getChannelName() {
    return channelName(ownChannel());
}

// Unique on this server, which has its own unique ID
std::string CManpackClient::getChannelUniqueID() {
    const ManpackChannelId channel = ownChannel();
    return channel == kNoChannel ? std::string() : std::to_string(channel);
}

std::string CManpackClient::getConfigFilePath() {
    return readString([](char *buffer, const size_t capacity) {
        return manpack->get_data_folder(manpack, buffer, capacity);
    });
}

std::string CManpackClient::getTempFilePath() {
    wchar_t folder[MAX_PATH + 1] = {};
    GetTempPathW(MAX_PATH + 1, folder);
    const std::wstring path = std::wstring(folder) + L"tre";
    CreateDirectoryW(path.c_str(), nullptr); // fails if it is there already
    return acre::wideToUtf8(path);
}

// The game's sounds go through CSoundPlayback; nothing in the radio engine asks the voice app to play a file
acre::Result CManpackClient::playSound(std::string, acre::vec3_fp32_t, const float32_t, const int32_t) {
    return acre::Result::notImplemented;
}
