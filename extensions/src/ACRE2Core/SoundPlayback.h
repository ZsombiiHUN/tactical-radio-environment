#pragma once

#include "compat.h"
#include "Macros.h"
#include "Lockable.h"
#include "Types.h"
#include "ACRE_VECTOR.h"

#include <chrono>
#include <map>
#include <vector>
#include <string>

class CSoundPlayback : public CLockable {
public:
    CSoundPlayback();
    acre::Result buildSound(const std::string& id, const std::string& content, int index, int total);
    acre::Result playSound(std::string id, acre::vec3_fp32_t position, acre::vec3_fp32_t direction, float volume, bool isWorld);

private:
    struct Upload {
        int next = 1;
        int total = 0;
        std::string base64;
        std::chrono::steady_clock::time_point updated;
    };
    struct Clip {
        const short* data;
        int count;
    };
    std::map<std::string, Clip> stock;
    std::map<std::string, Upload> uploads;
    std::map<std::string, std::vector<short>> bank;
};
