#pragma once


#include "compat.h"
#include "Macros.h"
#include "Lockable.h"
#include "Types.h"
#include "ACRE_VECTOR.h"
#include "SoundMonoChannel.h"
#include <array>
#include <atomic>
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
};
