#pragma once

#include "compat.h"

#include "Macros.h"
#include "Types.h"
#include "Lockable.h"

#include "SoundMixer.h"
#include "RadioBackground.h"
#include "PlayerAudio.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace tre {
class GameAudioCapture;
}

class CSoundEngine : public CLockable {
protected:
    CSoundMixer *soundMixer;
public:
    CSoundEngine( void );
    ~CSoundEngine();
    acre::Result onClientGameConnected( void ) { this->setIsRunning(true); return acre::Result::ok; };
    acre::Result onClientGameDisconnected( void ) { this->setIsRunning(false); this->setGameProcess(0); return acre::Result::ok; };

    acre::Result onEditPlaybackVoiceDataEvent(acre::id_t id, short* samples, int sampleCount, int channels);
    acre::Result onEditPostProcessVoiceDataEvent(acre::id_t id, short* samples, int sampleCount, int channels, const unsigned int* channelSpeakerArray, unsigned int* channelFillMask);
    acre::Result onEditMixedPlaybackVoiceDataEvent(short* samples, int sampleCount, int channels, const unsigned int speakerMask);

    // edited: TeamSpeak's flags, bit 1 is set here when the audio was changed
    acre::Result onEditCapturedVoiceDataEvent(short* samples, int sampleCount, int channels, int *edited);
    CSoundMixer * getSoundMixer() { return this->soundMixer; };
    DECLARE_MEMBER(BOOL, IsRunning);
    DECLARE_MEMBER(acre::CurveModel, CurveModel);
    DECLARE_MEMBER(float, CurveScale);
    DECLARE_MEMBER(int, ChannelCount);

public:
    // Radio background (RadioBackground.h): the sound of the game goes out on the radio with the voice.
    // The process ID of the connected game (0 when none), from the game's pipe connection.
    void setGameProcess(uint32_t processId);
    // From the game (setRadioBackground): allowed by the settings, gate open (no map, dialog, menu...), the gain of
    // the game sound, and why the gate is closed (one word, empty when open; older mods send none), the level setting
    // and whether the player is on a vehicle intercom headset (BackgroundShaper; older mods: 0.5 and no). Not
    // refreshed for kBackgroundTimeout counts as a closed gate.
    void setRadioBackground(bool enabled, bool open, float gain, const std::string &closedReason = std::string(),
        float level = 0.5f, bool headset = false);
    // Allowed by the game's setting (and a game is connected)
    bool radioBackgroundEnabled() const { return m_backgroundEnabled.load(std::memory_order_acquire); }
    // True when the game sound can be sent: allowed, and the game's sound is being captured.
    bool radioBackgroundReady() const;
    // Called when a transmission starts (true: send the game sound in the background band) and ends (false).
    void setBackgroundBand(bool active);
    bool getBackgroundBand() const { return m_backgroundBand.load(std::memory_order_acquire); }
    // During a band transmission: the channel stopped being able to take the band (a listener with an older plugin
    // joined, codec lowered...). The band format stays, so listeners notice nothing, but no game sound goes into it.
    // Returns true when this changed the state.
    bool setBackgroundSuppressed(bool suppressed);
    // What happened to the game sound in the band transmission that just ended (plugin log): length, how much of it
    // the gate was open and sound went out, its level, and what closed the gate. Taken once, when it ends.
    struct BackgroundReport {
        float seconds = 0.0f;
        int openPercent = 0;
        int soundPercent = 0;
        float peakDb = tre::dsp::BandMeter::kSilence;
        float rmsDb = tre::dsp::BandMeter::kSilence;
        std::string pausedBy; // space separated, empty when the gate never closed
        float voiceDb = tre::dsp::BandMeter::kSilence; // the talker's average voice level the background followed
        bool headset = false;                          // headset noise-cancelling was on at the end
    };
    BackgroundReport takeBackgroundReport();
    // Something kept the game sound out of the current band transmission for a while (shown in its report)
    void noteBackgroundPause(const std::string &why);
    // Plugin shutdown (after the game pipe and the RPC worker stopped): no capture thread or handle stays behind.
    void shutdownCapture();
    static constexpr std::chrono::milliseconds kBackgroundTimeout{5000};
    std::atomic<int> monitorEar{0};
    std::atomic<bool> monitoring{false};
private:
    tre::dsp::BackgroundRing monitorRing;
    std::vector<float> monitorInput, monitorOutput;
    tre::dsp::SidetoneFilter monitorFilter;

    // Starts or stops the capture for the current game process and setting; caller holds m_captureControl
    void applyCapture();

    tre::dsp::BackgroundRing m_backgroundRing;
    tre::GameAudioCapture *m_capture = nullptr;
    // Game process and setting changes and the capture decision taken from them happen one at a time, so a
    // disconnect (pipe thread) cannot be followed by a capture start for the old game (RPC thread)
    std::mutex m_captureControl;
    tre::dsp::BackgroundEncoder m_backgroundEncoder;
    tre::dsp::BackgroundFeed m_backgroundFeed;
    tre::dsp::BackgroundShaper m_backgroundShaper; // TeamSpeak's capture thread only
    std::vector<float> m_backgroundScratch;
    std::atomic<uint32_t> m_gameProcess{0};
    std::atomic<bool> m_backgroundEnabled{false};
    std::atomic<bool> m_backgroundOpen{false};
    std::atomic<float> m_backgroundGain{0.0f};
    std::atomic<float> m_backgroundLevel{0.5f};
    std::atomic<bool> m_backgroundHeadset{false};
    std::atomic<float> m_reportVoiceLevel{0.0f};
    std::atomic<int64_t> m_backgroundUpdated{0}; // steady clock, ms
    std::atomic<bool> m_backgroundBand{false};
    std::atomic<bool> m_backgroundRestart{false};
    std::atomic<bool> m_backgroundSuppressed{false};

    // Diagnostics of the current band transmission. Counters: TeamSpeak's capture thread; reasons: any thread.
    std::atomic<int64_t> m_reportFrames{0};
    std::atomic<int64_t> m_reportOpenFrames{0};
    std::atomic<int64_t> m_reportSoundFrames{0};
    std::atomic<bool> m_reportStale{false};      // the game stopped sending updates (gate closed by timeout)
    std::atomic<bool> m_reportSuppressed{false}; // the channel could not take the band for a while
    tre::dsp::BandMeter m_reportMeter;  // capture thread; read when the transmission has ended
    std::mutex m_reportLock;            // m_reportMeter reset/read, m_reportPausedBy, m_closedReason
    std::string m_reportPausedBy;
    std::string m_closedReason;         // the game's latest reason
};
