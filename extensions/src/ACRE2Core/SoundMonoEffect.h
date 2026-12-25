#pragma once

#include "compat.h"
#include "Lockable.h"
#include <string>
#include <map>
#include <concurrent_unordered_map.h>

class CSoundMonoEffect : public CLockable {
private:
    concurrency::concurrent_unordered_map<std::string, float> paramMap;
public:
    CSoundMonoEffect() { };
    virtual ~CSoundMonoEffect() { };
    virtual void process(short *samples, int sampleCount) = 0;
    // voice: the talker's voice alone, when the samples also hold their game sound (CSoundChannelMono::In)
    virtual void process(short *samples, int sampleCount, const short *voice) { (void)voice; this->process(samples, sampleCount); };
    void setParam(std::string paramName, float value) { paramMap[paramName] = value; };
    float getParam(std::string paramName) {
        if (paramMap.find(paramName) != paramMap.end()) {
            return paramMap[paramName];
        } else {
            return 0.0f;
        }
    };
};