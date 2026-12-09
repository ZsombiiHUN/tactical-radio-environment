#pragma once
/*
 * TRE receiver noise: what an analog radio plays when jamming holds its squelch open with nobody transmitting (the
 * "you are being jammed" tell, issue #15). It is the radio's own receiver chain (RadioVoice, analog FM) fed with
 * silence at a low signal quality: the same hiss and discriminator clicks a weak transmission has, through the same
 * receiver filter and speaker. Digital voice receivers stay silent without a signal, so only analog radios use this.
 */

#include "RadioVoice.h"

namespace tre {
namespace dsp {

class ReceiverNoise {
public:
    // Level of the open-squelch noise against the receiver's noise on a weak transmission: a radio hissing with
    // nobody talking is a tell, not a punishment, so it stays a little below a received voice (tre_audio_lab)
    static constexpr float kIdleLevel = 0.35f;

    // samples: output, mono -1..1. quality: how much of the noise the receiver's quieting removes (0 = all noise).
    // setup: the receiving radio (its profile is ignored: always analog). loudSpeaker: heard through its speaker.
    void process(float *samples, int count, float quality, const RadioSetup &setup, bool loudSpeaker);
    void reset();
private:
    RadioVoice m_voice;
};

} // namespace dsp
} // namespace tre
