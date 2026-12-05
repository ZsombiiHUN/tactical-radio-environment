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
    CAcreSettings *settings = CAcreSettings::getInstance();
    const bool noise = !this->getParam("disableNoise") && !settings->getDisableRadioNoise();
    const bool isLoudSpeaker = getParam("isLoudSpeaker") > 0.0f;
    const bool enhanced = !settings->getDisableEnhancedAudio();
    const int profile = (this->getParam("signalModel") >= 0.5f) ? 1 : 0;

    this->radioFilter->process(samples, sampleCount, 1, static_cast<acre::volume_t>(this->getParam("signalQuality")), noise, isLoudSpeaker, enhanced, profile);
};
