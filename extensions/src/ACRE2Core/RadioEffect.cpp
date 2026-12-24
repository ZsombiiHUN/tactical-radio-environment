#include "RadioEffect.h"


CRadioEffect::CRadioEffect() {
    radioFilter = new CFilterRadio();
    this->setParam("signalQuality", 0.0f);
    this->setParam("isLoudSpeaker", 0.0f);
    this->setParam("signalModel", 0.0f);
};
CRadioEffect::~CRadioEffect() {
    delete radioFilter;
}
void CRadioEffect::process(short *samples, int sampleCount) {
    this->process(samples, sampleCount, nullptr);
}

void CRadioEffect::process(short *samples, int sampleCount, const short *voice) {
    CAcreSettings *settings = CAcreSettings::getInstance();
    const float noise = this->getParam("disableNoise") || settings->getDisableRadioNoise() ? 0.0f : settings->radioNoiseLevel.load();
    const bool isLoudSpeaker = getParam("isLoudSpeaker") > 0.0f;
    const bool enhanced = !settings->getDisableEnhancedAudio();
    // Radios of the link (tre::dsp::packRadioSetup): 0/1 from old mod versions mean a generic analog/digital radio
    const float signalModel = this->getParam("signalModel");

    this->radioFilter->process(samples, sampleCount, 1, static_cast<acre::volume_t>(this->getParam("signalQuality")), noise, isLoudSpeaker, enhanced, signalModel, voice);
};
