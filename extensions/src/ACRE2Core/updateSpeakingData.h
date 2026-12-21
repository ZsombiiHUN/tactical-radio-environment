#pragma once

#include "compat.h"
#include "Types.h"
#include "Macros.h"
#include "Log.h"
#include "IRpcFunction.h"
#include "Player.h"

#include "IServer.h"
#include "Engine.h"

#include "TextMessage.h"
#include "RadioVoice.h"

#include <algorithm>

// Effect slot of the wall muffling (between the radio effect in slot 2 and the volume in slot 7)
#define OCCLUSION_INSERT 5
// Values per radio in a radio ("r") speaking update
#define RADIO_PARAMS 8

RPC_FUNCTION(updateSpeakingData) {

    CPlayer *speaker = nullptr;

    const std::string speakingType = vMessage->getParameterAsString(0);
    const acre::id_t playerId = static_cast<acre::id_t>(vMessage->getParameterAsInt(1));
    const bool speaksBabbel = vMessage->getParameterAsInt(2) == 1;
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->lock();
    if (playerId == CEngine::getInstance()->getSelf()->getId() && speakingType == "r") {
        //speaker = CEngine::getInstance()->getSelf();
    } else {
        if (!speaker) {
            auto it = CEngine::getInstance()->speakingList.find(playerId);
            if (it != CEngine::getInstance()->speakingList.end()) {
                speaker = (CPlayer *)it->second;
            }
        }
    }
    TRACE("SPEAKING DATA: %s", vMessage->getData());
    bool unmute = false;

    if (speaker) {
        LOCK(speaker);
        if ((speakingType == "d") || (speakingType == "i") || (speakingType == "z")) {
            if (((speaker->getInitType() != "d") && (speaker->getInitType() != "i") && (speaker->getInitType() != "z")) || speakingType != speaker->getInitType()) {
                speaker->setInitType(speakingType);
                if (speaker->channels[0]) {
                    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->releaseChannel(speaker->channels[0]);
                    speaker->channels[0] = NULL;
                }
                CEngine::getInstance()->getSoundEngine()->getSoundMixer()->acquireChannel(&speaker->channels[0], 4800, false);
                if (speaksBabbel) {
                    speaker->channels[0]->setEffectInsert(0, "acre_babbel");
                }
                speaker->channels[0]->setMixdownEffectInsert(0, "acre_positional");
                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("speakingType", static_cast<float32_t>(acre::Speaking::direct));
                if (speakingType == "i") {
                    speaker->channels[0]->setEffectInsert(2, "acre_radio");
                    speaker->channels[0]->getEffectInsert(2)->setParam("disableNoise", true);
                    speaker->channels[0]->getEffectInsert(2)->setParam("signalQuality", 1.0f);
                    // Wired vehicle intercom sound
                    tre::dsp::RadioSetup intercom;
                    intercom.transmitter = tre::dsp::RadioModel::intercom;
                    intercom.receiver = tre::dsp::RadioModel::intercom;
                    intercom.speaker = tre::dsp::RadioModel::intercom;
                    speaker->channels[0]->getEffectInsert(2)->setParam("signalModel", tre::dsp::packRadioSetup(intercom));
                    speaker->channels[0]->getMixdownEffectInsert(0)->setParam("speakingType", static_cast<float32_t>(acre::Speaking::intercom));
                } else {
                    // Walls and objects between talker and listener muffle the voice
                    speaker->channels[0]->setEffectInsert(OCCLUSION_INSERT, "acre_occlusion");
                }
                speaker->channels[0]->setEffectInsert(7, "acre_volume");
            }
            speaker->setSpeakingType(speakingType == "i" ? acre::Speaking::intercom : acre::Speaking::direct);
            if (speaker->channels[0]) {
                speaker->channels[0]->getEffectInsert(7)->setParam("volume", vMessage->getParameterAsFloat(3));

                // Parameter 10: occlusion (1 clear .. 0 blocked), sent by TRE; absent means clear
                CSoundMonoEffect *occlusionEffect = speaker->channels[0]->getEffectInsert(OCCLUSION_INSERT);
                if (occlusionEffect) {
                    occlusionEffect->setParam("occlusion", vMessage->getParameterCount() > 10 ? vMessage->getParameterAsFloat(10) : 1.0f);
                    // Parameter 11: vehicle cabin (0 none .. 1 maximum), sent by TRE 0.3+; absent means none
                    occlusionEffect->setParam("cabin", vMessage->getParameterCount() > 11 ? vMessage->getParameterAsFloat(11) : 0.0f);
                }

                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("speakerPosX", vMessage->getParameterAsFloat(4));
                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("speakerPosZ", vMessage->getParameterAsFloat(5));
                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("speakerPosY", vMessage->getParameterAsFloat(6));

                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("headVectorX", vMessage->getParameterAsFloat(7));
                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("headVectorZ", vMessage->getParameterAsFloat(8));
                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("headVectorY", vMessage->getParameterAsFloat(9));

                speaker->channels[0]->getMixdownEffectInsert(0)->setParam("curveScale", speaker->getSelectableCurveScale());
            }
        } else if (speakingType == "r") {
            // Unmute them here. Dynamically muting and unmuting them when they transmit on a radio
            // cuts down on bandwidth and complexity. Now there is no more need to transmit lists of
            // radios or transfer radio ownerships around. Speakers just use whatever radio ID they
            // want.
            // Channel 0 is direct speech, radio channels start at 1. Ignore radios beyond the channel array
            // and beyond the parameters actually sent (RADIO_PARAMS per radio after the 4 header values):
            // volume, signal quality, signal model (radios of the link, tre::dsp::packRadioSetup; 0 analog, 1 digital from old
            // mod versions), loudspeaker, position x/y/z, occlusion.
            const int32_t maxRadioChannels = static_cast<int32_t>(speaker->channels.size()) - 1;
            const int32_t sentRadios = (static_cast<int32_t>(vMessage->getParameterCount()) - 4) / RADIO_PARAMS;
            const int32_t count = (std::max)(0, (std::min)({vMessage->getParameterAsInt(3), maxRadioChannels, sentRadios}));
            for (int32_t i = count + 1; i <= maxRadioChannels; ++i) {
                if (speaker->channels[i]) {
                    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->releaseChannel(speaker->channels[i]);
                    speaker->channels[i] = nullptr;
                }
            }
            if (count > 0) {
                speaker->setSpeakingType(acre::Speaking::radio);
                unmute = true;
            }
            for (int32_t i = 0; i < count; ++i) {
                const int32_t channelId = i + 1;
                const int32_t base = 4 + (i * RADIO_PARAMS);
                if (!speaker->channels[channelId]) {
                    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->acquireChannel(&speaker->channels[channelId], 4800, false);
                    if (speaksBabbel)
                        speaker->channels[channelId]->setEffectInsert(0, "acre_babbel");
                    speaker->channels[channelId]->setEffectInsert(7, "acre_volume");
                    speaker->channels[channelId]->getEffectInsert(7)->setParam("volume", vMessage->getParameterAsFloat(base));

                    speaker->channels[channelId]->setEffectInsert(2, "acre_radio");
                    speaker->channels[channelId]->getEffectInsert(2)->setParam("disableNoise", false);
                    speaker->channels[channelId]->getEffectInsert(2)->setParam("signalQuality", vMessage->getParameterAsFloat(base + 1));

                    // A radio's loudspeaker behind a wall sounds muffled too
                    speaker->channels[channelId]->setEffectInsert(OCCLUSION_INSERT, "acre_occlusion");

                    speaker->channels[channelId]->setMixdownEffectInsert(0, "acre_positional");
                }

                if (speaker->channels[channelId]) {
                    const float isLoudSpeaker = vMessage->getParameterAsFloat(base + 3);
                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("speakingType", static_cast<float32_t>(acre::Speaking::radio));

                    speaker->channels[channelId]->getEffectInsert(7)->setParam("volume", vMessage->getParameterAsFloat(base));

                    speaker->channels[channelId]->getEffectInsert(2)->setParam("disableNoise", FALSE);
                    speaker->channels[channelId]->getEffectInsert(2)->setParam("signalQuality", vMessage->getParameterAsFloat(base + 1));
                    speaker->channels[channelId]->getEffectInsert(2)->setParam("signalModel", vMessage->getParameterAsFloat(base + 2));
                    speaker->channels[channelId]->getEffectInsert(2)->setParam("isLoudSpeaker", isLoudSpeaker);

                    CSoundMonoEffect *occlusionEffect = speaker->channels[channelId]->getEffectInsert(OCCLUSION_INSERT);
                    if (occlusionEffect) {
                        occlusionEffect->setParam("occlusion", isLoudSpeaker ? vMessage->getParameterAsFloat(base + 7) : 1.0f);
                    }

                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("isLoudSpeaker", isLoudSpeaker);
                    if (isLoudSpeaker) {
                        speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("isWorld", 0x00000001);
                    } else {
                        speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("isWorld", 0x00000000);
                    }

                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("speakerPosX", vMessage->getParameterAsFloat(base + 4));
                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("speakerPosZ", vMessage->getParameterAsFloat(base + 5));
                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("speakerPosY", vMessage->getParameterAsFloat(base + 6));

                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("headVectorX", 0.0f);
                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("headVectorZ", 1.0f);
                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("headVectorY", 0.0f);
                    speaker->channels[channelId]->getMixdownEffectInsert(0)->setParam("curveScale", speaker->getSelectableCurveScale());
                }
            }
        } else if (speakingType == "s" || speakingType == "g") {
            if ((speaker->getInitType() != "s" && speaker->getInitType() != "g") || speakingType != speaker->getInitType()) {
                speaker->setInitType(speakingType);
                if (speaker->channels[0]) {
                    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->releaseChannel(speaker->channels[0]);
                    speaker->channels[0] = NULL;
                }
                CEngine::getInstance()->getSoundEngine()->getSoundMixer()->acquireChannel(&speaker->channels[0], 4800, false);
                speaker->channels[0]->setEffectInsert(7, "acre_volume");
            }
            if (speakingType == "s") {
                speaker->setSpeakingType(acre::Speaking::spectate);
            } else {
                speaker->setSpeakingType(acre::Speaking::god);
            }
            unmute = true;
            if (speaker->channels[0]) {
                speaker->channels[0]->getEffectInsert(7)->setParam("volume", vMessage->getParameterAsFloat(3));
            }
        } else {
            speaker->setSpeakingType(acre::Speaking::unknown);
        }
        UNLOCK(speaker);
    }
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->unlock();

    if (unmute) {
        if (CEngine::getInstance()->getClient()->getMuted(playerId) == acre::Result::ok) {
            CEngine::getInstance()->getClient()->setMuted(playerId, false);
        }
    }

    return acre::Result::ok;
}
public:
    inline void setName(const char *const value) final { m_Name = value; }
    inline const char* getName() const final { return m_Name; }

protected:
    const char* m_Name;
};
