#pragma once

#include "IClient.h"
#include "TsFunctions.h"
#include <thread>
#include <mutex>
#include <chrono>
#include <map>
#include <set>
#include <string>
#include <vector>

class CTS3Client: public IClient {
public:

    //static TS3Functions ts3Functions;

    CTS3Client() { };
    ~CTS3Client() { };

    acre::Result initialize( void );

    acre::Result setMuted(const acre::id_t id_, const bool muted_);
    acre::Result setMuted(std::list<acre::id_t> idList_, const bool muted_);

    acre::Result getMuted(const acre::id_t id_);

    acre::Result stop();
    acre::Result start(const acre::id_t id_);

    acre::Result exPersistVersion( void );

    acre::Result setClientMetadata(const char *const data);

    acre::Result enableMicrophone(const bool status_);

    void releaseGameInput() override;
    // TeamSpeak's answer to a request made with a return code. False if the request was not one of ours.
    bool onServerReply(const std::string &returnCode_, const unsigned int error_);

    /*!
    * \brief Handles local player starting speaking.
    *
    * \param[in]    speakingType_    ACRE speaking type
    *
    * \return       acre::Result::ok if operation successful
    */
    acre::Result localStartSpeaking(const acre::Speaking speakingType_);

    /*!
    * \brief Handles local player starting speaking.
    *
    * \param[in]    speakingType_    ACRE speaking type
    * \param[in]    radioId_         Unique radio ideintifier
    *
    * \return       acre::Result::ok if operation successful
    */
    acre::Result localStartSpeaking(const acre::Speaking speakingType_, std::string radioId_);

    /*!
     * \brief Handles local player stopping speaking.
     *
     * \param[in]    speakingType_    ACRE speaking type
     *
     * \return       acre::Result::ok if operation successful
     */
    acre::Result localStopSpeaking(const acre::Speaking speakingType_ );

    std::string getTempFilePath( void );
    std::string getConfigFilePath(void);

    acre::Result playSound(std::string path_, acre::vec3_fp32_t position_, const float32_t volume_, const int32_t looping_);

    std::string getUniqueId( );
    std::string getServerName(void);
    std::string getChannelName(void);
    std::string getChannelUniqueID(void);

    bool getVAD();

    acre::Result microphoneOpen(const bool status_);

    acre::Result unMuteAll( void );

    acre::Result moveToServerTS3Channel();
    acre::Result moveToPreviousTS3Channel();
    uint64 findChannelByNames(std::vector<std::string> details_);
    uint32_t getWordMatches(const std::string& string1_, const std::string& string2_);
    uint32_t levenshteinDistance(const std::string& string1_, const std::string& string2_);
    std::string removeSubstrings(std::string string_, std::string substring_);
    acre::Result updateTs3ChannelDetails(std::vector<std::string> details_);
    acre::Result updateShouldSwitchTS3Channel(const bool state_);
    bool shouldSwitchTS3Channel();


    inline void setState(acre::State value) final { m_state = value; }
    inline acre::State getState() const final { return m_state; }

    bool radioBackgroundAllowed(std::string *reason = nullptr) final;

    DECLARE_MEMBER(bool, hadVAD);
    DECLARE_MEMBER(bool, InputActive);
    DECLARE_MEMBER(bool, OnRadio);
    DECLARE_MEMBER(int32_t, TsSpeakingState);
    DECLARE_MEMBER(bool, RadioPTTDown);
    DECLARE_MEMBER(bool, IntercomPTTDown);
    DECLARE_MEMBER(bool, GodPTTDown);
    DECLARE_MEMBER(bool, ZeusPTTDown);
    DECLARE_MEMBER(bool, MainPTTDown);
    DECLARE_MEMBER(bool, DirectFirst);
    DECLARE_MEMBER(bool, HitTSSpeakingEvent);
    DECLARE_MEMBER(bool, IsX3DInitialized);
    DECLARE_MEMBER(uint32_t, SpeakerMask);
    DECLARE_MEMBER(uint64, PreviousTSChannel);
    DECLARE_MEMBER(std::vector<std::string>, Ts3ChannelDetails);
    DECLARE_MEMBER(bool, ShouldSwitchTS3Channel)
protected:
    // A talk key that is held, "unknown" when none is
    acre::Speaking heldSpeakingKey();

    std::recursive_mutex m_inputMutex;
    acre::Speaking m_keyedSpeaking = acre::Speaking::unknown; // talk key pressed last, of those still held
    std::string m_keyedRadioId; // radio of the radio key
    bool m_mutedInput = false;
    uint64 m_mutedInputTab = 0; // server tab m_mutedInput belongs to
    std::mutex m_muteMutex;
    static std::string uniqueIdOf(const uint64 tab_, const anyID id_);
    // Unique IDs of the clients muted for the game. Not client IDs: TeamSpeak keeps a mute when either side reconnects,
    // and the client then has another ID.
    std::set<std::string> m_gameMutes;
    // Unmutes the server refused: TeamSpeak shows these clients as unmuted, but still does not let us hear them
    std::set<std::string> m_refusedUnmutes;
    // Return code -> unique IDs we asked to unmute, until the server answers
    std::map<std::string, std::vector<std::string>> m_pendingUnmutes;
    // Unique ID -> when we asked to unmute it. Only those of the last second before the connection ends count (see start).
    std::map<std::string, std::chrono::steady_clock::time_point> m_recentUnmutes;
    // These need m_muteMutex
    void forgetOldUnmutes();
    bool isGameMute(const std::string &uniqueId_) const { return m_gameMutes.count(uniqueId_) != 0 || m_refusedUnmutes.count(uniqueId_) != 0; }
    acre::Result requestUnmute(const uint64 tab_, const std::vector<anyID> &clients_);
    std::thread m_versionThreadHandle;
    char *m_vadLevel;

    acre::State m_state;
};
