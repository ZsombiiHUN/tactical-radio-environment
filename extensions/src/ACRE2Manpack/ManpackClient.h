#pragma once

#include "compat.h"

#include "IClient.h"
#include "Types.h"

#include "manpack_plugin.h"

#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern const ManpackHost *manpack;

// Manpack as TRE's voice app: what the radio engine asks of it, and which way of speaking the microphone is in.
//
// Manpack keeps the player's own push-to-talk or voice activation apart from the microphone a plugin holds open, so
// unlike in TeamSpeak the two can overlap freely: the radio holds the microphone open, and when it lets go the player
// is speaking directly exactly if their own key or voice still has it open (updateDirectSpeech).
class CManpackClient : public IClient {
public:
    acre::Result initialize() final;

    // Starts and stops with the connection to a Manpack server. Starting ends in the background: another voice app
    // may still have the game's pipes.
    acre::Result start(const acre::id_t id) final;
    acre::Result stop() final;

    acre::Result setMuted(const acre::id_t id, const bool muted) final;
    acre::Result setMuted(std::list<acre::id_t> idList, const bool muted) final;
    acre::Result getMuted(const acre::id_t id) final;
    acre::Result unMuteAll() final;

    acre::Result enableMicrophone(const bool status) final;
    acre::Result microphoneOpen(const bool status) final;
    void releaseGameInput() final;

    acre::Result localStartSpeaking(const acre::Speaking speakingType) final;
    acre::Result localStartSpeaking(const acre::Speaking speakingType, const std::string radioId) final;
    acre::Result localStopSpeaking(const acre::Speaking speakingType) final;
    // Starts or ends direct speech after the player's own talking or the radio changed
    void updateDirectSpeech();

    std::string getTempFilePath() final;
    std::string getConfigFilePath() final;
    std::string getUniqueId() final;
    std::string getServerName() final;
    std::string getChannelName() final;
    std::string getChannelUniqueID() final;

    acre::Result playSound(std::string path, acre::vec3_fp32_t position, const float32_t volume, const int32_t looping) final;

    acre::Result moveToServerTS3Channel() final;
    acre::Result moveToPreviousTS3Channel() final;
    acre::Result updateTs3ChannelDetails(std::vector<std::string> details) final;
    acre::Result updateShouldSwitchTS3Channel(const bool state) final;
    bool shouldSwitchTS3Channel() final;

    void setState(acre::State value) final { m_state = value; }
    acre::State getState() const final { return m_state; }

    bool radioBackgroundAllowed(std::string *reason = nullptr) final;

    // Everyone on the server
    static std::vector<ManpackClientId> clients();

private:
    struct PushToTalk {
        acre::Speaking type;
        bool down;
        std::string radioId;
    };

    void run();
    // Manpack stays quiet about people who come and go while the player is in the game
    static void setInGame(const bool inGame);
    bool waitForPipes() const;
    PushToTalk *pushToTalk(const acre::Speaking speakingType);
    const PushToTalk *heldPushToTalk() const;
    ManpackChannelId ownChannel() const;
    acre::id_t getSelfId() const;

    std::atomic<acre::State> m_state{acre::State::stopped};
    std::thread m_thread;
    HANDLE m_mark = nullptr; // while this plugin serves the game (CNamedPipeServer::manpackMark)

    std::recursive_mutex m_inputMutex; // the members up to the blank line
    // In the order in which they win while several are held
    std::array<PushToTalk, 4> m_pushToTalk{{
        {acre::Speaking::radio, false, ""},
        {acre::Speaking::god, false, ""},
        {acre::Speaking::zeus, false, ""},
        {acre::Speaking::intercom, false, ""},
    }};
    bool m_blocked = false; // microphone closed by the game

    std::mutex m_channelMutex; // the members below
    std::vector<std::string> m_channelDetails; // channel name, channel password, name of the game's server
    ManpackChannelId m_previousChannel = 0;
    std::atomic<bool> m_shouldSwitchChannel{false};
};
