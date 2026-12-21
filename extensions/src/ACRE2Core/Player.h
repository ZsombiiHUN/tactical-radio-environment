#pragma once


#include "compat.h"
#include "Macros.h"
#include "Lockable.h"
#include "Types.h"
#include "ACRE_VECTOR.h"
#include "SoundMonoChannel.h"
#include "RadioBackground.h"
#include <array>
#include <atomic>
#include <memory>
#include "Log.h"

class CPlayer : public CLockable {
protected:
    void init(acre::id_t id);
public:
    std::array<CSoundChannelMono *, 32> channels;

    CPlayer(acre::id_t id);
    CPlayer( void );
    
    void clearSoundChannels();
    ~CPlayer( void ) {
        clearSoundChannels();
    };

    DECLARE_MEMBER(acre::id_t, Id);
    DECLARE_MEMBER(acre::vec3_fp32_t, WorldPosition);
    DECLARE_MEMBER(acre::vec3_fp32_t, HeadVector);
    // Listener surroundings for the room sound (own player only): 0 open .. 1 closed, typical wall distance (m).
    // Written by the RPC thread, read by the TeamSpeak audio thread: atomic.
public:
    inline void setEnclosure(const float value) { m_Enclosure.store(value, std::memory_order_relaxed); }
    inline float getEnclosure() const { return m_Enclosure.load(std::memory_order_relaxed); }
    inline void setRoomSize(const float value) { m_RoomSize.store(value, std::memory_order_relaxed); }
    inline float getRoomSize() const { return m_RoomSize.load(std::memory_order_relaxed); }
    // Remote talker sends their game sound above the voice (radio background, RadioBackground.h); set by the RPC
    // thread, read by the TeamSpeak audio thread. The decoder is used by the audio thread only (player locked).
    inline void setBackgroundBand(const bool value) { m_BackgroundBand.store(value, std::memory_order_release); }
    inline bool getBackgroundBand() const { return m_BackgroundBand.load(std::memory_order_acquire); }
    std::unique_ptr<tre::dsp::BackgroundDecoder> backgroundDecoder;
    // What arrived in the band during this transmission (plugin log at its end); audio thread only (player locked),
    // read after the player left speakingList
    tre::dsp::BandMeter backgroundMeter;
    // The advertised transmission is independent of the listener's current mix.
    DECLARE_MEMBER(acre::Speaking, TransmissionType);
    DECLARE_MEMBER(int32_t, TransmissionLanguage);
    DECLARE_MEMBER(acre::Speaking, SpeakingType);

    DECLARE_MEMBER(acre::volume_t, Volume);
    DECLARE_MEMBER(acre::volume_t, PreviousVolume);
    DECLARE_MEMBER(acre::volume_t, SignalQuality);
    DECLARE_MEMBER(char *, SignalModel);
    DECLARE_MEMBER(BOOL, IsLoudSpeaker);

    DECLARE_MEMBER(std::string, CurrentRadioId);

    DECLARE_MEMBER(char *, name);
    DECLARE_MEMBER(float, AmplitudeCoef);

    DECLARE_MEMBER(float, AttenAverageSum);
    DECLARE_MEMBER(int, AttenCount);
    DECLARE_MEMBER(float, SelectableCurveScale);
    DECLARE_MEMBER(std::string, NetId);
    DECLARE_MEMBER(std::string, InitType);

private:
    std::atomic<float> m_Enclosure{0.0f};
    std::atomic<float> m_RoomSize{40.0f};
    std::atomic<bool> m_BackgroundBand{false};
};
